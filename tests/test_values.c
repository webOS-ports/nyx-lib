// Copyright (c) 2026 Herman van Hazendonk <github.com@herrie.org>
// SPDX-License-Identifier: Apache-2.0

/* What the library answers itself: events, a device's own values, the LED
 * configuration, error texts, and the helpers for modules.
 * Build and run: tests/run-host-tests.sh */

#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <glib.h>
#include <glib/gstdio.h>

#include <nyx/nyx_client.h>
#include <nyx/nyx_module.h>
#include <nyx/module/nyx_utils.h>

/* function, event type, type value, field, the field's type. The whole field is
 * compared, so it is filled byte by byte, except for a bool. */
#define EVENT(name, event_t, event_type, field, field_t) \
static void test_##name(void) \
{ \
	event_t event; \
	field_t value; \
	memset(&event, 0, sizeof(event)); \
	memset(&value, 0, sizeof(value)); \
	memset(&event.field, 1, sizeof(event.field)); \
	event._parent.type = event_type; \
	g_assert_cmpint(name((nyx_event_handle_t) &event, &value), ==, NYX_ERROR_NONE); \
	g_assert_cmpmem(&value, sizeof(value), &event.field, sizeof(event.field)); \
	event._parent.type = NYX_EVENT_UNDEFINED; \
	g_assert_cmpint(name((nyx_event_handle_t) &event, &value), ==, NYX_ERROR_WRONG_DEVICE_TYPE); \
	g_assert_cmpint(name(NULL, &value), ==, NYX_ERROR_INVALID_HANDLE); \
}

EVENT(nyx_keys_event_get_key, nyx_event_keys_t,
      NYX_EVENT_KEYS, key, int32_t)
EVENT(nyx_keys_event_get_key_type, nyx_event_keys_t,
      NYX_EVENT_KEYS, key_type, nyx_key_type_t)
EVENT(nyx_keys_event_get_key_is_press, nyx_event_keys_t,
      NYX_EVENT_KEYS, key_is_press, bool)
EVENT(nyx_keys_event_get_key_is_auto_repeat, nyx_event_keys_t,
      NYX_EVENT_KEYS, key_is_auto_repeat, bool)
EVENT(nyx_sensor_als_event_get_intensity, nyx_event_sensor_als_t,
      NYX_EVENT_SENSOR_ALS, item.intensity_in_lux, int32_t)
EVENT(nyx_sensor_proximity_event_get_presence, nyx_event_sensor_proximity_t,
      NYX_EVENT_SENSOR_PROXIMITY, item.presence, int32_t)
EVENT(nyx_touchpanel_event_get_type, nyx_event_touchpanel_t,
      NYX_EVENT_TOUCHPANEL, type, nyx_touchpanel_event_type_t)
EVENT(nyx_bluetooth_input_detect_event_get_data, nyx_event_bluetooth_input_detect_t,
      NYX_EVENT_BLUETOOTH_INPUT_DETECT, item, nyx_bluetooth_input_detect_event_item_t)
EVENT(nyx_sensor_acceleration_event_get_item, nyx_event_sensor_acceleration_t,
      NYX_EVENT_SENSOR_ACCELERATION, item, nyx_sensor_acceleration_event_item_t)
EVENT(nyx_sensor_angular_velocity_event_get_item, nyx_event_sensor_angular_velocity_t,
      NYX_EVENT_SENSOR_ANGULAR_VELOCITY, item, nyx_sensor_angular_velocity_event_item_t)
EVENT(nyx_sensor_bearing_event_get_item, nyx_event_sensor_bearing_t,
      NYX_EVENT_SENSOR_BEARING, item, nyx_sensor_bearing_event_item_t)
EVENT(nyx_sensor_gravity_event_get_item, nyx_event_sensor_gravity_t,
      NYX_EVENT_SENSOR_GRAVITY, item, nyx_sensor_gravity_event_item_t)
EVENT(nyx_sensor_linear_acceleration_event_get_item, nyx_event_sensor_linear_acceleration_t,
      NYX_EVENT_SENSOR_LINEAR_ACCELERATION, item, nyx_sensor_linear_acceleration_event_item_t)
EVENT(nyx_sensor_magnetic_field_event_get_item, nyx_event_sensor_magnetic_field_t,
      NYX_EVENT_SENSOR_MAGNETIC_FIELD, item, nyx_sensor_magnetic_field_event_item_t)
EVENT(nyx_sensor_orientation_event_get_item, nyx_event_sensor_orientation_t,
      NYX_EVENT_SENSOR_ORIENTATION, item, nyx_sensor_orientation_event_item_t)
EVENT(nyx_sensor_rotation_event_get_item, nyx_event_sensor_rotation_t,
      NYX_EVENT_SENSOR_ROTATION, item, nyx_sensor_rotation_event_item_t)
EVENT(nyx_sensor_shake_event_get_item, nyx_event_sensor_shake_t,
      NYX_EVENT_SENSOR_SHAKE, item, nyx_sensor_shake_event_item_t)

static void test_touches(void)
{
	nyx_event_touchpanel_t event;
	nyx_touchpanel_event_item_t *touches = NULL;
	int32_t count = -1;

	memset(&event, 0, sizeof(event));
	event._parent.type = NYX_EVENT_TOUCHPANEL;
	event.item_count = 2;
	g_assert_cmpint(nyx_touchpanel_event_get_touches((nyx_event_handle_t) &event,
	                &touches, &count), ==, NYX_ERROR_NONE);
	g_assert_true(touches == event.item_array);
	g_assert_cmpint(count, ==, 2);
	event._parent.type = NYX_EVENT_KEYS;
	g_assert_cmpint(nyx_touchpanel_event_get_touches((nyx_event_handle_t) &event,
	                &touches, &count), ==, NYX_ERROR_WRONG_DEVICE_TYPE);
	g_assert_cmpint(nyx_touchpanel_event_get_touches(NULL, &touches, &count), ==,
	                NYX_ERROR_INVALID_HANDLE);
}

static void test_device_values(void)
{
	nyx_display_device_t display;
	nyx_haptics_device_t haptics;
	nyx_display_metrics_t metrics;
	int32_t value = -1;

	memset(&display, 0, sizeof(display));
	memset(&display.display_metrics, 1, sizeof(display.display_metrics));
	memset(&metrics, 0, sizeof(metrics));
	display.original.type = NYX_DEVICE_DISPLAY;
	g_assert_cmpint(nyx_display_get_metrics(&display.original, &metrics), ==, NYX_ERROR_NONE);
	g_assert_cmpmem(&metrics, sizeof(metrics), &display.display_metrics, sizeof(metrics));
	display.original.type = NYX_DEVICE_LED;
	g_assert_cmpint(nyx_display_get_metrics(&display.original, &metrics), ==,
	                NYX_ERROR_WRONG_DEVICE_TYPE);
	g_assert_cmpint(nyx_display_get_metrics(NULL, &metrics), ==, NYX_ERROR_INVALID_HANDLE);

	memset(&haptics, 0, sizeof(haptics));
	haptics.original.type = NYX_DEVICE_HAPTICS;
	haptics.haptic_effect_id = 5;
	g_assert_cmpint(nyx_haptics_get_effect_id(&haptics.original, &value), ==, NYX_ERROR_NONE);
	g_assert_cmpint(value, ==, 5);
	g_assert_cmpint(nyx_haptics_set_dampening_factor(&haptics.original, 6), ==, NYX_ERROR_NONE);
	g_assert_cmpint(nyx_haptics_get_dampening_factor(&haptics.original, &value), ==,
	                NYX_ERROR_NONE);
	g_assert_cmpint(value, ==, 6);
	haptics.original.type = NYX_DEVICE_LED;
	g_assert_cmpint(nyx_haptics_get_effect_id(&haptics.original, &value), ==,
	                NYX_ERROR_WRONG_DEVICE_TYPE);
	g_assert_cmpint(nyx_haptics_set_dampening_factor(NULL, 6), ==, NYX_ERROR_INVALID_HANDLE);
	g_assert_cmpint(nyx_haptics_get_dampening_factor(NULL, &value), ==,
	                NYX_ERROR_INVALID_HANDLE);
}

#define FIRST_PARAMETER NYX_LED_CONTROLLER_CORE_EFFECT_BRIGHTNESS
#define LAST_PARAMETER  NYX_LED_CONTROLLER_CORE_EFFECT_COLOUR_BLUE

static void test_led_configuration(void)
{
	nyx_led_controller_core_configuration_handle_t handle = NULL;
	int32_t value = -5;
	int parameter;
	bool final = true;

	g_assert_cmpint(nyx_led_controller_core_configuration_create(
	                    NYX_LED_CONTROLLER_EFFECT_LED_SET, NULL), ==, NYX_ERROR_INVALID_VALUE);
	g_assert_cmpint(nyx_led_controller_core_configuration_create(
	                    NYX_LED_CONTROLLER_EFFECT_LED_SET, &handle), ==, NYX_ERROR_NONE);

	/* Black is a colour; none given is something else. */
	g_assert_cmpint(nyx_led_controller_core_configuration_get_param(handle,
	                NYX_LED_CONTROLLER_CORE_EFFECT_COLOUR_RED, &value), ==, NYX_ERROR_NONE);
	g_assert_cmpint(value, ==, NYX_LED_CONTROLLER_CORE_COLOUR_UNSET);

	/* Each has a place of its own. */
	for (parameter = FIRST_PARAMETER; parameter <= LAST_PARAMETER; parameter++)
		g_assert_cmpint(nyx_led_controller_core_configuration_set_param(handle, parameter,
		                100 + parameter), ==, NYX_ERROR_NONE);

	for (parameter = FIRST_PARAMETER; parameter <= LAST_PARAMETER; parameter++)
	{
		g_assert_cmpint(nyx_led_controller_core_configuration_get_param(handle, parameter,
		                &value), ==, NYX_ERROR_NONE);
		g_assert_cmpint(value, ==, 100 + parameter);
	}

	g_assert_cmpint(nyx_led_controller_core_configuration_set_param(handle,
	                NYX_LED_CONTROLLER_CORE_EFFECT_COLOUR_RED, 256), ==, NYX_ERROR_INVALID_VALUE);
	g_assert_cmpint(nyx_led_controller_core_configuration_set_param(handle,
	                NYX_LED_CONTROLLER_CORE_EFFECT_COLOUR_RED, -2), ==, NYX_ERROR_INVALID_VALUE);

	/* An unknown one leaves the caller without a value: not "no error". */
	g_assert_cmpint(nyx_led_controller_core_configuration_set_param(handle, 1000, 1), ==,
	                NYX_ERROR_INVALID_VALUE);
	g_assert_cmpint(nyx_led_controller_core_configuration_get_param(handle, 1000, &value), ==,
	                NYX_ERROR_INVALID_VALUE);

	g_assert_cmpint(nyx_led_controller_core_configuration_is_finalized(handle, &final), ==,
	                NYX_ERROR_NONE);
	g_assert_false(final);
	g_assert_cmpint(nyx_led_controller_core_configuration_finalize(handle), ==, NYX_ERROR_NONE);
	g_assert_cmpint(nyx_led_controller_core_configuration_is_finalized(handle, &final), ==,
	                NYX_ERROR_NONE);
	g_assert_true(final);
	g_assert_cmpint(nyx_led_controller_core_configuration_release(handle), ==, NYX_ERROR_NONE);

	g_assert_cmpint(nyx_led_controller_core_configuration_set_param(NULL, FIRST_PARAMETER, 1),
	                ==, NYX_ERROR_INVALID_HANDLE);
	g_assert_cmpint(nyx_led_controller_core_configuration_get_param(NULL, FIRST_PARAMETER,
	                &value), ==, NYX_ERROR_INVALID_HANDLE);
	g_assert_cmpint(nyx_led_controller_core_configuration_finalize(NULL), ==,
	                NYX_ERROR_INVALID_HANDLE);
	g_assert_cmpint(nyx_led_controller_core_configuration_is_finalized(NULL, &final), ==,
	                NYX_ERROR_INVALID_HANDLE);
	g_assert_cmpint(nyx_led_controller_core_configuration_release(NULL), ==, NYX_ERROR_NONE);
}

/* The defaults that make each effect show. */
static void test_led_effects(void)
{
	static const struct
	{
		nyx_led_controller_effect_type_t effect;
		nyx_led_controller_parameter_type_t parameter;
		int32_t value;
	} effects[] =
	{
		{ NYX_LED_CONTROLLER_EFFECT_LED_DOUBLE_PULSE, NYX_LED_CONTROLLER_CORE_EFFECT_REPEAT_DELAY, 3000 },
		{ NYX_LED_CONTROLLER_EFFECT_LED_FADE, NYX_LED_CONTROLLER_CORE_EFFECT_SIDE_FADE_OUT, 600 },
		{ NYX_LED_CONTROLLER_EFFECT_FULL_FADE, NYX_LED_CONTROLLER_CORE_EFFECT_SECOND_OUT, 400 },
		{ NYX_LED_CONTROLLER_EFFECT_LED_PULSATE, NYX_LED_CONTROLLER_CORE_EFFECT_FADE_IN, 1500 },
	};
	size_t n;

	for (n = 0; n < G_N_ELEMENTS(effects); n++)
	{
		nyx_led_controller_core_configuration_handle_t handle = NULL;
		int32_t value = -1;

		g_assert_cmpint(nyx_led_controller_core_configuration_create(effects[n].effect,
		                &handle), ==, NYX_ERROR_NONE);
		g_assert_cmpint(nyx_led_controller_core_configuration_get_param(handle,
		                effects[n].parameter, &value), ==, NYX_ERROR_NONE);
		g_assert_cmpint(value, ==, effects[n].value);
		nyx_led_controller_core_configuration_release(handle);
	}
}

/* The texts are looked up by position. */
static void test_error_texts(void)
{
	g_assert_cmpstr(nyx_error_to_string(NYX_ERROR_NONE), ==, "Operation successful");
	g_assert_cmpstr(nyx_error_to_string(NYX_ERROR_GENERIC), ==, "Generic error");
	g_assert_cmpstr(nyx_error_to_string(NYX_ERROR_BAD_CHECKSUM), ==, "Bad checksum");
	g_assert_true(g_str_has_prefix(nyx_error_to_string(NYX_ERROR_INCOMPATIBLE_LIBRARY),
	                               "The nyx-lib being used is incompatible"));
	g_assert_cmpstr(nyx_error_to_string(NYX_ERROR_INCOMPATIBLE_LIBRARY + 1), ==,
	                "Unknown error");
	g_assert_cmpstr(nyx_error_to_string((nyx_error_t) -1), ==, "Unknown error");
}

static gchar *file_with(const char *text)
{
	gchar *path = NULL;
	int fd = g_file_open_tmp("nyx-values-XXXXXX", &path, NULL);

	g_assert_cmpint(fd, >=, 0);
	close(fd);
	g_assert_true(g_file_set_contents(path, text, -1, NULL));
	return path;
}

static void test_read_value(void)
{
	static const struct
	{
		const char *text;
		int32_t value;
	} values[] =
	{
		{ "42\n", 42 },
		{ "-7", -7 },
		{ "0", 0 },
		{ "", -1 },
		{ "none\n", -1 },
		{ "2147483647\n", INT32_MAX },
		/* More than fits: the most there is, on every architecture. */
		{ "3000000000\n", INT32_MAX },
		{ "-3000000000\n", INT32_MIN },
		{ "99999999999999999999999999\n", INT32_MAX },
	};
	size_t n;

	for (n = 0; n < G_N_ELEMENTS(values); n++)
	{
		gchar *path = file_with(values[n].text);

		g_assert_cmpint(nyx_utils_read_value(path), ==, values[n].value);
		g_unlink(path);
		g_free(path);
	}

	g_assert_cmpint(nyx_utils_read_value("/no/such/file"), ==, -1);
	g_assert_cmpint(nyx_utils_read_value("/"), ==, -1);
	g_assert_cmpint(nyx_utils_read_value(NULL), ==, -1);
}

static void test_read(void)
{
	gchar *path = file_with("Charging\n\n");
	char text[32] = "stale", tiny[5] = "????";

	g_assert_cmpint(nyx_utils_read(path, text, sizeof(text)), ==, 8);
	g_assert_cmpstr(text, ==, "Charging");
	g_assert_cmpint(nyx_utils_read(path, tiny, sizeof(tiny)), ==, 4);
	g_assert_cmpstr(tiny, ==, "Char");
	g_assert_cmpint(nyx_utils_read(path, tiny, 1), ==, 0);
	g_assert_cmpstr(tiny, ==, "");
	g_assert_cmpint(nyx_utils_read(path, tiny, 0), ==, -1);
	g_assert_cmpint(nyx_utils_read(path, NULL, 5), ==, -1);

	/* The buffer holds a string after a failure too. */
	g_assert_cmpint(nyx_utils_read("/no/such/file", text, sizeof(text)), ==, -1);
	g_assert_cmpstr(text, ==, "");
	strcpy(text, "stale");
	g_assert_cmpint(nyx_utils_read(NULL, text, sizeof(text)), ==, -1);
	g_assert_cmpstr(text, ==, "");
	strcpy(text, "stale");
	g_assert_cmpint(nyx_utils_read("/", text, sizeof(text)), ==, -1);
	g_assert_cmpstr(text, ==, "");

	g_assert_true(g_file_set_contents(path, "", 0, NULL));
	g_assert_cmpint(nyx_utils_read(path, text, sizeof(text)), ==, 0);
	g_unlink(path);
	g_free(path);
}

static void test_write(void)
{
	gchar *path = file_with("");
	char text[32], word[] = "mem";

	nyx_utils_write_value(path, INT32_MIN);
	g_assert_cmpint(nyx_utils_read(path, text, sizeof(text)), ==, 11);
	g_assert_cmpstr(text, ==, "-2147483648");

	g_assert_true(g_file_set_contents(path, "", 0, NULL));
	nyx_utils_write(path, word, 3);
	g_assert_cmpint(nyx_utils_read(path, text, sizeof(text)), ==, 3);
	g_assert_cmpstr(text, ==, "mem");

	/* Nothing to do, or nowhere to do it: no crash. */
	nyx_utils_write(path, word, 0);
	nyx_utils_write(path, NULL, 3);
	nyx_utils_write(NULL, word, 3);
	nyx_utils_write("/no/such/file", word, 3);
	nyx_utils_write("/dev/full", word, 3);
	nyx_utils_write_value(NULL, 1);
	nyx_utils_write_value("/no/such/file", 1);
	nyx_utils_write_value("/dev/full", 1);
	g_unlink(path);
	g_free(path);
}

typedef struct
{
	pthread_mutex_t mutex;
	pthread_cond_t cond;
	pthread_t thread;
	nyx_device_handle_t handle;
	nyx_callback_status_t status;
	bool called;
} answer_t;

static void on_callback(nyx_device_handle_t handle, nyx_callback_status_t status,
                        void *context)
{
	answer_t *answer = context;

	pthread_mutex_lock(&answer->mutex);
	answer->handle = handle;
	answer->status = status;
	answer->thread = pthread_self();
	answer->called = true;
	pthread_cond_signal(&answer->cond);
	pthread_mutex_unlock(&answer->mutex);
}

/* On arm64 this needs more stack than anywhere else. */
static void test_async_callback(void)
{
	answer_t answer = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER };
	nyx_device_t device;

	memset(&device, 0, sizeof(device));
	g_assert_cmpint(nyx_utils_async_callback(NULL, on_callback,
	                NYX_CALLBACK_STATUS_DONE, &answer), ==, NYX_ERROR_INVALID_VALUE);
	g_assert_cmpint(nyx_utils_async_callback(&device, NULL,
	                NYX_CALLBACK_STATUS_DONE, &answer), ==, NYX_ERROR_INVALID_VALUE);

	g_assert_cmpint(nyx_utils_async_callback(&device, on_callback,
	                NYX_CALLBACK_STATUS_CANCELLED, &answer), ==, NYX_ERROR_NONE);

	pthread_mutex_lock(&answer.mutex);

	while (!answer.called)
	{
		pthread_cond_wait(&answer.cond, &answer.mutex);
	}

	g_assert_true(answer.handle == &device);
	g_assert_cmpint(answer.status, ==, NYX_CALLBACK_STATUS_CANCELLED);
	g_assert_false(pthread_equal(answer.thread, pthread_self()));
	pthread_mutex_unlock(&answer.mutex);
}

static gpointer log_something(gpointer data)
{
	return (gpointer) getNyxContext();
}

/* Modules log from threads of their own. */
static void test_log_context(void)
{
	GThread *threads[4];
	size_t n;

	for (n = 0; n < G_N_ELEMENTS(threads); n++)
	{
		threads[n] = g_thread_new("log", log_something, NULL);
	}

	for (n = 0; n < G_N_ELEMENTS(threads); n++)
	{
		g_assert_true(g_thread_join(threads[n]) == (gpointer) getNyxContext());
	}
}

#define ADD_EVENT(name) g_test_add_func("/values/event/" #name, test_##name)

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	ADD_EVENT(nyx_keys_event_get_key);
	ADD_EVENT(nyx_keys_event_get_key_type);
	ADD_EVENT(nyx_keys_event_get_key_is_press);
	ADD_EVENT(nyx_keys_event_get_key_is_auto_repeat);
	ADD_EVENT(nyx_sensor_als_event_get_intensity);
	ADD_EVENT(nyx_sensor_proximity_event_get_presence);
	ADD_EVENT(nyx_touchpanel_event_get_type);
	ADD_EVENT(nyx_bluetooth_input_detect_event_get_data);
	ADD_EVENT(nyx_sensor_acceleration_event_get_item);
	ADD_EVENT(nyx_sensor_angular_velocity_event_get_item);
	ADD_EVENT(nyx_sensor_bearing_event_get_item);
	ADD_EVENT(nyx_sensor_gravity_event_get_item);
	ADD_EVENT(nyx_sensor_linear_acceleration_event_get_item);
	ADD_EVENT(nyx_sensor_magnetic_field_event_get_item);
	ADD_EVENT(nyx_sensor_orientation_event_get_item);
	ADD_EVENT(nyx_sensor_rotation_event_get_item);
	ADD_EVENT(nyx_sensor_shake_event_get_item);
	g_test_add_func("/values/event/touches", test_touches);
	g_test_add_func("/values/device", test_device_values);
	g_test_add_func("/values/led-configuration", test_led_configuration);
	g_test_add_func("/values/led-effects", test_led_effects);
	g_test_add_func("/values/error-texts", test_error_texts);
	g_test_add_func("/values/read-value", test_read_value);
	g_test_add_func("/values/read", test_read);
	g_test_add_func("/values/write", test_write);
	g_test_add_func("/values/async-callback", test_async_callback);
	g_test_add_func("/values/log-context", test_log_context);
	return g_test_run();
}
