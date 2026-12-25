// Copyright (c) 2026 Herman van Hazendonk <github.com@herrie.org>
// SPDX-License-Identifier: Apache-2.0

#ifndef FAKE_MODULE_H_
#define FAKE_MODULE_H_

#include <nyx/nyx_module.h>

typedef struct
{
	nyx_device_t parent;
	int32_t brightness;
	int32_t arguments;

	/* What the library answered to calls no module should make. */
	nyx_error_t below;
	nyx_error_t beyond;
	nyx_error_t missing;
	nyx_error_t no_device;
	nyx_error_t no_name;
	nyx_error_t no_description;
} fake_device_t;

#endif
