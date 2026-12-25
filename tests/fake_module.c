// Copyright (c) 2026 Herman van Hazendonk <github.com@herrie.org>
// SPDX-License-Identifier: Apache-2.0

/* A module for test_device.c, which picks what it does by the arguments of its
 * id: "Main:fail" and so on. Built once more for each entry point that a module
 * may lack. */

#include <stdlib.h>
#include <string.h>

#include <nyx/nyx_module.h>

#include "fake_module.h"

#ifndef FAKE_NO_MAJOR
int32_t _nyx_module_get_api_version_major(void)
{
#ifdef FAKE_OTHER_MAJOR
	return NYX_API_VERSION_MAJOR + 1;
#else
	return NYX_API_VERSION_MAJOR;
#endif
}
#endif

#ifndef FAKE_NO_MINOR
int32_t _nyx_module_get_api_version_minor(void)
{
	return NYX_API_VERSION_MINOR;
}
#endif

#ifndef FAKE_NO_NAME
const char *_nyx_module_get_name(void)
{
	return "Main";
}
#endif

#ifndef FAKE_NO_TYPE
nyx_device_type_t _nyx_module_get_type(void)
{
	return NYX_DEVICE_LED;
}
#endif

nyx_error_t fake_set_brightness(nyx_device_t *device, int32_t brightness)
{
	((fake_device_t *) device)->brightness = brightness;
	return NYX_ERROR_NONE;
}

nyx_error_t fake_get_brightness(nyx_device_t *device, int32_t *brightness)
{
	*brightness = ((fake_device_t *) device)->brightness;
	return NYX_ERROR_NONE;
}

nyx_error_t fake_get_brightness_doubled(nyx_device_t *device,
                                        int32_t *brightness)
{
	*brightness = 2 * ((fake_device_t *) device)->brightness;
	return NYX_ERROR_NONE;
}

#ifndef FAKE_NO_OPEN
static nyx_error_t register_all(nyx_instance_t instance, nyx_device_t *device)
{
	nyx_error_t error;

	nyx_module_set_name(instance, device, "first name");
	nyx_module_set_name(instance, device, "fake");
	nyx_module_set_description(instance, device, "first description");
	nyx_module_set_description(instance, device, "A module for the tests");

	error = nyx_module_register_method(instance, device,
	                                   NYX_LED_SET_BRIGHTNESS_MODULE_METHOD, "fake_set_brightness");

	if (NYX_ERROR_NONE != error)
	{
		return error;
	}

	return nyx_module_register_method(instance, device,
	                                  NYX_LED_GET_BRIGHTNESS_MODULE_METHOD, "fake_get_brightness");
}

nyx_error_t nyx_module_open(nyx_instance_t instance, nyx_device_t **device_out)
{
	fake_device_t *device;
	char *argument = NULL;
	int32_t count = 0;

	nyx_module_get_argument_count(instance, &count);

	if (count > 1)
	{
		nyx_module_get_argument_value(instance, 1, &argument);
	}

	device = calloc(1, sizeof(*device));

	if (NULL == device)
	{
		return NYX_ERROR_OUT_OF_MEMORY;
	}

	if (NYX_ERROR_NONE != register_all(instance, &device->parent))
	{
		free(device);
		return NYX_ERROR_GENERIC;
	}

	device->arguments = count;

	if (argument && 0 == strcmp(argument, "fail"))
	{
		free(device);
		return NYX_ERROR_OUT_OF_MEMORY;
	}

	if (argument && 0 == strcmp(argument, "nothing"))
	{
		free(device);
		return NYX_ERROR_NONE;
	}

	if (argument && 0 == strcmp(argument, "probe"))
	{
		char *value = NULL;

		device->below = nyx_module_get_argument_value(instance, -1, &value);
		device->beyond = nyx_module_get_argument_value(instance, count, &value);
		device->missing = nyx_module_register_method(instance, &device->parent,
		                  NYX_GET_EVENT_MODULE_METHOD, "no_such_function");
		device->no_device = nyx_module_register_method(instance, NULL,
		                    NYX_GET_EVENT_MODULE_METHOD, "fake_get_brightness");
		device->no_name = nyx_module_set_name(instance, NULL, "name");
		device->no_description = nyx_module_set_description(instance, NULL, "text");
		/* The later registration counts. */
		nyx_module_register_method(instance, &device->parent,
		                           NYX_LED_GET_BRIGHTNESS_MODULE_METHOD, "fake_get_brightness_doubled");
	}

	*device_out = &device->parent;
	return NYX_ERROR_NONE;
}
#endif

#ifndef FAKE_NO_CLOSE
nyx_error_t nyx_module_close(nyx_device_t *device)
{
	/* The library may not have freed these yet. */
	nyx_error_t error = 0 == strcmp(device->name, "fake") &&
	                    0 == strcmp(device->description, "A module for the tests") ?
	                    NYX_ERROR_NONE : NYX_ERROR_GENERIC;

	free(device);
	return error;
}
#endif
