// Copyright (c) 2010-2023 LG Electronics, Inc.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//
// SPDX-License-Identifier: Apache-2.0
/**
 *******************************************************************************
 * @file nyx_async.c
 *
 * @brief nyx async implementation
 *
 *******************************************************************************
 */

#include <limits.h>
#include <pthread.h>
#include <stdlib.h>

#include <nyx/nyx_client.h>
#include <nyx/nyx_module.h>
#include "msgid.h"

#define CALLBACK_STACK_SIZE 65536

struct callback_data
{
	nyx_device_t *device_ptr;
	nyx_device_callback_function_t callback;
	nyx_callback_status_t status;
	void *context;
};

static void *callback_thread(void *ptr)
{
	struct callback_data *d = (struct callback_data *)ptr;

	d->callback(d->device_ptr, d->status, d->context);

	free(ptr);
	return NULL;
}

nyx_error_t nyx_utils_async_callback(nyx_device_t *device_in_ptr,
                                     nyx_device_callback_function_t callback, nyx_callback_status_t status,
                                     void *context)
{
	if (NULL == device_in_ptr)
	{
		nyx_warn(MSGID_NYX_CALLBACK_DEVICE_PTR_NULL, 0,
		         "Device pointer is null, no device to use in call");
		return NYX_ERROR_INVALID_VALUE;
	}

	if (NULL == callback)
	{
		nyx_warn(MSGID_NYX_CALLBACK_PTR_NULL, 0,
		         "Callback pointer is null, no callback to call");
		return NYX_ERROR_INVALID_VALUE;
	}

	struct sched_param param;

	/*
	 * The least a thread may have depends on the architecture: on arm64 it is
	 * 128 KiB, and asking for less is refused.
	 */
	size_t stack_size = CALLBACK_STACK_SIZE;

	if (stack_size < (size_t) PTHREAD_STACK_MIN)
	{
		stack_size = PTHREAD_STACK_MIN;
	}

	pthread_attr_t thread_attr;

	pthread_attr_init(&thread_attr);

	pthread_attr_setdetachstate(&thread_attr, PTHREAD_CREATE_DETACHED);

	pthread_attr_setschedpolicy(&thread_attr, SCHED_OTHER);

	pthread_attr_setinheritsched(&thread_attr, PTHREAD_EXPLICIT_SCHED);

	param.sched_priority = sched_get_priority_max(SCHED_OTHER);

	pthread_attr_setschedparam(&thread_attr, &param);

	if (pthread_attr_setstacksize(&thread_attr, stack_size))
	{
		nyx_error(MSGID_NYX_ASYNC_CALLBACK_ERR, 0,
		          "Could not set the stack size of the callback thread");
		pthread_attr_destroy(&thread_attr);
		return NYX_ERROR_GENERIC;
	}

	pthread_t thread;
	struct callback_data *d = (struct callback_data *)calloc(1,
	                          sizeof(struct callback_data));

	if(d == NULL)
	{
		nyx_error(MSGID_NYX_PTHREAD_CREATE_ERR, 0, "Could not allocate the memory");
		pthread_attr_destroy(&thread_attr);
		return NYX_ERROR_OUT_OF_MEMORY;
	}
	d->device_ptr = device_in_ptr;
	d->callback = callback;
	d->status = status;
	d->context = context;

	if (pthread_create(&thread, &thread_attr, callback_thread, d))
	{
		nyx_error(MSGID_NYX_PTHREAD_CREATE_ERR, 0, "Could not create a new thread");
		free(d);
		pthread_attr_destroy(&thread_attr);
		return NYX_ERROR_GENERIC;
	}

	/*
	 * The new thread keeps no reference to the attributes, so they can go as
	 * soon as it exists. Every path out of here used to leave them
	 * initialised and never released.
	 */
	pthread_attr_destroy(&thread_attr);

	return NYX_ERROR_NONE;
}
