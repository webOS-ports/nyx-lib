// Copyright (c) 2026 Herman van Hazendonk <github.com@herrie.org>
// SPDX-License-Identifier: Apache-2.0

/* Finding, opening and closing devices, with modules that are really loaded.
 * Build and run: tests/run-host-tests.sh */

#include <dirent.h>
#include <dlfcn.h>
#include <string.h>

#include <glib.h>

#include <nyx/nyx_client.h>
#include <nyx/nyx_module.h>

#include "nyx_core_impl.h"
#include "fake_module.h"

static int open_descriptors(void)
{
	DIR *dir = opendir("/proc/self/fd");
	int count = 0;

	g_assert_nonnull(dir);

	while (readdir(dir))
	{
		count++;
	}

	closedir(dir);
	return count;
}

static bool is_loaded(const char *directory, const char *file)
{
	gchar *path = g_strdup_printf("%s/%s", directory, file);
	void *module = dlopen(path, RTLD_NOW | RTLD_NOLOAD);

	g_free(path);

	if (module)
	{
		dlclose(module);
	}

	return NULL != module;
}

static nyx_error_t open_led(const char *id, nyx_device_handle_t *handle)
{
	return nyx_device_open(NYX_DEVICE_LED, id, handle);
}

/* Open, use, close, open again: the second session starts afresh. */
static void test_open_close(void)
{
	int descriptors, n;

	nyx_init();
	descriptors = open_descriptors();

	for (n = 0; n < 3; n++)
	{
		nyx_device_handle_t handle = NULL;
		int32_t brightness = -1;

		g_assert_cmpint(open_led("Main", &handle), ==, NYX_ERROR_NONE);
		g_assert_nonnull(handle);
		g_assert_true(is_loaded(NYX_MODULE_DIR, "nyxLedMain.module"));
		g_assert_cmpint(((fake_device_t *) handle)->arguments, ==, 1);
		g_assert_cmpint(((nyx_device_t *) handle)->type, ==, NYX_DEVICE_LED);

		g_assert_cmpint(nyx_led_get_brightness(handle, &brightness), ==, NYX_ERROR_NONE);
		g_assert_cmpint(brightness, ==, 0);
		g_assert_cmpint(nyx_led_set_brightness(handle, 40), ==, NYX_ERROR_NONE);
		g_assert_cmpint(nyx_led_get_brightness(handle, &brightness), ==, NYX_ERROR_NONE);
		g_assert_cmpint(brightness, ==, 40);

		g_assert_cmpint(nyx_device_close(handle), ==, NYX_ERROR_NONE);
		g_assert_false(is_loaded(NYX_MODULE_DIR, "nyxLedMain.module"));
		g_assert_cmpint(open_descriptors(), ==, descriptors);
	}

	nyx_deinit();
}

static void test_two_at_once(void)
{
	nyx_device_handle_t first = NULL, second = NULL;
	int32_t brightness = -1;

	g_assert_cmpint(open_led("Main", &first), ==, NYX_ERROR_NONE);
	g_assert_cmpint(open_led("Main", &second), ==, NYX_ERROR_NONE);
	g_assert_true(first != second);

	g_assert_cmpint(nyx_led_set_brightness(second, 7), ==, NYX_ERROR_NONE);
	g_assert_cmpint(nyx_device_close(first), ==, NYX_ERROR_NONE);
	g_assert_cmpint(nyx_led_get_brightness(second, &brightness), ==, NYX_ERROR_NONE);
	g_assert_cmpint(brightness, ==, 7);
	g_assert_cmpint(nyx_device_close(second), ==, NYX_ERROR_NONE);
}

/* The library allocated a name, a description and a method table for a device
 * that the module then freed; the leak checker looks for them. */
static void test_failed_open(void)
{
	nyx_device_handle_t handle = NULL;
	int n;

	for (n = 0; n < 3; n++)
	{
		g_assert_cmpint(open_led("Main:fail", &handle), ==, NYX_ERROR_OUT_OF_MEMORY);
		g_assert_null(handle);
		g_assert_false(is_loaded(NYX_MODULE_DIR, "nyxLedMain.module"));
	}

	g_assert_cmpint(open_led("Main", &handle), ==, NYX_ERROR_NONE);
	g_assert_cmpint(nyx_device_close(handle), ==, NYX_ERROR_NONE);
}

/* "No error", and no device either. */
static void test_open_without_device(void)
{
	nyx_device_handle_t handle = NULL;

	g_assert_cmpint(open_led("Main:nothing", &handle), ==, NYX_ERROR_DEVICE_UNAVAILABLE);
	g_assert_null(handle);
	g_assert_false(is_loaded(NYX_MODULE_DIR, "nyxLedMain.module"));
}

static void test_module_functions(void)
{
	nyx_device_handle_t handle = NULL;
	fake_device_t *device;
	int32_t brightness = -1;

	g_assert_cmpint(open_led("Main:probe:third", &handle), ==, NYX_ERROR_NONE);
	device = (fake_device_t *) handle;

	g_assert_cmpint(device->arguments, ==, 3);
	g_assert_cmpint(device->below, ==, NYX_ERROR_VALUE_OUT_OF_RANGE);
	g_assert_cmpint(device->beyond, ==, NYX_ERROR_VALUE_OUT_OF_RANGE);
	g_assert_cmpint(device->missing, ==, NYX_ERROR_NOT_IMPLEMENTED);
	g_assert_cmpint(device->no_device, ==, NYX_ERROR_INVALID_HANDLE);
	g_assert_cmpint(device->no_name, ==, NYX_ERROR_INVALID_HANDLE);
	g_assert_cmpint(device->no_description, ==, NYX_ERROR_INVALID_HANDLE);

	g_assert_cmpint(nyx_led_set_brightness(handle, 21), ==, NYX_ERROR_NONE);
	g_assert_cmpint(nyx_led_get_brightness(handle, &brightness), ==, NYX_ERROR_NONE);
	g_assert_cmpint(brightness, ==, 42);
	g_assert_cmpint(nyx_device_close(handle), ==, NYX_ERROR_NONE);

	/* A name may be set without an instance. */
	{
		nyx_device_t local;

		memset(&local, 0, sizeof(local));
		g_assert_cmpint(nyx_module_set_name(NULL, &local, "n"), ==, NYX_ERROR_NONE);
		g_assert_cmpint(nyx_module_set_description(NULL, &local, "d"), ==, NYX_ERROR_NONE);
		g_assert_cmpstr(local.name, ==, "n");
		g_assert_cmpstr(local.description, ==, "d");
		g_free(local.name);
		g_free(local.description);
	}
}

static void test_bad_modules(void)
{
	static const struct
	{
		const char *id;
		nyx_error_t error;
	} modules[] =
	{
		{ "NoSuchModule", NYX_ERROR_DEVICE_NOT_EXIST },
		{ "", NYX_ERROR_DEVICE_NOT_EXIST },
		{ "NoOpen", NYX_ERROR_UNSUPPORTED_DEVICE_TYPE },
		{ "NoClose", NYX_ERROR_UNSUPPORTED_DEVICE_TYPE },
		{ "NoMajor", NYX_ERROR_UNSUPPORTED_DEVICE_TYPE },
		{ "NoMinor", NYX_ERROR_UNSUPPORTED_DEVICE_TYPE },
		{ "NoName", NYX_ERROR_UNSUPPORTED_DEVICE_TYPE },
		{ "NoType", NYX_ERROR_UNSUPPORTED_DEVICE_TYPE },
		{ "OtherMajor", NYX_ERROR_INCOMPATIBLE_LIBRARY },
	};
	nyx_device_handle_t handle = NULL;
	size_t n;

	for (n = 0; n < G_N_ELEMENTS(modules); n++)
	{
		gchar *file = g_strdup_printf("nyxLed%s.module", modules[n].id);

		g_test_message("%s", file);
		g_assert_cmpint(open_led(modules[n].id, &handle), ==, modules[n].error);
		g_assert_null(handle);
		g_assert_false(is_loaded(NYX_MODULE_DIR, file));
		g_free(file);
	}

	g_assert_cmpint(nyx_device_open(NYX_DEVICE_ILLEGAL_DEVICE, "Main", &handle), ==,
	                NYX_ERROR_UNSUPPORTED_DEVICE_TYPE);
	g_assert_cmpint(open_led(NULL, &handle), ==, NYX_ERROR_INVALID_VALUE);
	g_assert_cmpint(open_led("Main", NULL), ==, NYX_ERROR_INVALID_VALUE);
	g_assert_cmpint(nyx_device_close(NULL), ==, NYX_ERROR_INVALID_HANDLE);
}

/* Only the mock directory has this one. */
static void test_mock_module(void)
{
	nyx_device_handle_t handle = NULL;

	g_assert_cmpint(open_led("Mock", &handle), ==, NYX_ERROR_NONE);
	g_assert_true(is_loaded(NYX_MODULE_MOCK_DIR, "nyxLedMock.module"));
	g_assert_cmpint(nyx_device_close(handle), ==, NYX_ERROR_NONE);
}

/* How many times each id comes up. */
static GHashTable *list_leds(nyx_device_filter_t filter)
{
	GHashTable *seen = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
	nyx_device_iterator_handle_t iterator = NULL;
	nyx_device_id_t id = NULL;

	g_assert_cmpint(nyx_device_get_iterator(NYX_DEVICE_LED, filter, &iterator), ==,
	                NYX_ERROR_NONE);
	g_assert_nonnull(iterator);

	while (NYX_ERROR_NONE == nyx_device_iterator_get_next_id(iterator, &id) && id)
	{
		g_assert_true(g_hash_table_add(seen, g_strdup(id)));
	}

	/* It stays at the end. */
	g_assert_cmpint(nyx_device_iterator_get_next_id(iterator, &id), ==, NYX_ERROR_NONE);
	g_assert_null(id);
	g_assert_cmpint(nyx_device_iterator_get_next_id(iterator, NULL), ==,
	                NYX_ERROR_INVALID_VALUE);
	g_assert_cmpint(nyx_device_release_iterator(iterator), ==, NYX_ERROR_NONE);
	return seen;
}

static void test_iterator(void)
{
	nyx_device_iterator_handle_t iterator = NULL;
	nyx_device_id_t id = "unset";
	GHashTable *seen;

	/* Files of other types, without the suffix or without an id do not count:
	 * see run-host-tests.sh. */
	seen = list_leds(NYX_FILTER_DEFAULT);
	g_assert_cmpuint(g_hash_table_size(seen), ==, 8);
	g_assert_true(g_hash_table_contains(seen, "Main"));
	g_assert_false(g_hash_table_contains(seen, "Mock"));
	g_hash_table_destroy(seen);

	seen = list_leds(NYX_FILTER_INCLUDE_MOCK_DEVICES);
	g_assert_cmpuint(g_hash_table_size(seen), ==, 9);
	g_assert_true(g_hash_table_contains(seen, "Mock"));
	g_hash_table_destroy(seen);

	/* No device of the type: no iterator, and that is no error. */
	iterator = (nyx_device_iterator_handle_t) &id;
	g_assert_cmpint(nyx_device_get_iterator(NYX_DEVICE_CEC, NYX_FILTER_DEFAULT,
	                                        &iterator), ==, NYX_ERROR_NONE);
	g_assert_null(iterator);
	g_assert_cmpint(nyx_device_iterator_get_next_id(iterator, &id), ==,
	                NYX_ERROR_INVALID_HANDLE);
	g_assert_null(id);
	g_assert_cmpint(nyx_device_release_iterator(NULL), ==, NYX_ERROR_NONE);

	g_assert_cmpint(nyx_device_get_iterator(NYX_DEVICE_ILLEGAL_DEVICE,
	                                        NYX_FILTER_DEFAULT, &iterator), ==, NYX_ERROR_WRONG_DEVICE_TYPE);
	g_assert_cmpint(nyx_device_get_iterator(NYX_DEVICE_LED, NYX_FILTER_DEFAULT, NULL),
	                ==, NYX_ERROR_INVALID_VALUE);
}

static void test_library(void)
{
	g_assert_cmpint(nyx_init(), ==, NYX_ERROR_NONE);
	g_assert_cmpint(nyx_get_api_version_major(), ==, NYX_API_VERSION_MAJOR);
	g_assert_cmpint(nyx_get_api_version_minor(), ==, NYX_API_VERSION_MINOR);
	g_assert_nonnull(nyx_get_library_version());
	g_assert_cmpstr(nyx_core_device_type_to_string(NYX_DEVICE_LED), ==, "Led");
	g_assert_cmpint(nyx_deinit(), ==, NYX_ERROR_NONE);
}

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	g_test_add_func("/device/open-close", test_open_close);
	g_test_add_func("/device/two-at-once", test_two_at_once);
	g_test_add_func("/device/failed-open", test_failed_open);
	g_test_add_func("/device/open-without-device", test_open_without_device);
	g_test_add_func("/device/module-functions", test_module_functions);
	g_test_add_func("/device/bad-modules", test_bad_modules);
	g_test_add_func("/device/mock-module", test_mock_module);
	g_test_add_func("/device/iterator", test_iterator);
	g_test_add_func("/device/library", test_library);
	return g_test_run();
}
