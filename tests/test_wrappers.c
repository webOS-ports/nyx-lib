// Copyright (c) 2026 Herman van Hazendonk <github.com@herrie.org>
// SPDX-License-Identifier: Apache-2.0

/* The functions that hand a call on to the module: each has to reach the method
 * it is named after with its arguments in order, and to refuse a missing handle,
 * a device of another type and a method the module does not have.
 *
 * A wrapper added to the library wants a WRAPPER() here and a line in main().
 * Build and run: tests/run-host-tests.sh */

#include <string.h>

#include <glib.h>

#include <nyx/nyx_client.h>
#include <nyx/nyx_module.h>
#include <nyx/client/nyx_security.h>
#include <nyx/client/nyx_security2.h>

/* The old security functions are deprecated, not gone. */
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

/* Something no wrapper returns of its own accord. */
#define ANSWER NYX_ERROR_ALREADY_UP_TO_DATE

/* The wrapper takes devices of any type. */
#define ANY_TYPE NYX_DEVICE_ILLEGAL_DEVICE

static nyx_device_t the_device;
static int calls;

/* Addresses to tell pointer arguments apart by. */
static int64_t places[16];

static const nyx_haptics_configuration_t vibration = { .period = 31, .type = 1 };
static const nyx_led_controller_effect_t effect =
{
	.required = { .led = NYX_LED_CONTROLLER_KEYPAD },
	.backlight = { .callback_context = &places[15] },
};

static void a_callback(nyx_device_handle_t handle, nyx_callback_status_t status,
                       void *context)
{
}

/* function, its method's type, device type, method, the method's parameters,
 * whether they are the ones passed, the arguments to pass */
#define WRAPPER(name, method_t, device_type, method, parameters, same, arguments) \
static nyx_error_t stub_##name parameters \
{ \
	g_assert_true(d == &the_device); \
	g_assert_true(same); \
	calls++; \
	return ANSWER; \
} \
static void test_##name(void) \
{ \
	const method_t stub = stub_##name; \
	GHashTable *methods = g_hash_table_new(g_direct_hash, g_direct_equal); \
	nyx_device_handle_t handle = NULL; \
	g_assert_cmpint(name arguments, ==, NYX_ERROR_INVALID_HANDLE); \
	handle = &the_device; \
	memset(&the_device, 0, sizeof(the_device)); \
	the_device.type = device_type; \
	g_assert_cmpint(name arguments, ==, NYX_ERROR_NOT_IMPLEMENTED); \
	the_device.method_hash_table = methods; \
	g_assert_cmpint(name arguments, ==, NYX_ERROR_NOT_IMPLEMENTED); \
	g_hash_table_insert(methods, GINT_TO_POINTER(method), (gpointer) stub); \
	calls = 0; \
	g_assert_cmpint(name arguments, ==, ANSWER); \
	g_assert_cmpint(calls, ==, 1); \
	if (ANY_TYPE != device_type) \
	{ \
		the_device.type = NYX_DEVICE_GENERIC; \
		g_assert_cmpint(name arguments, ==, NYX_ERROR_WRONG_DEVICE_TYPE); \
		g_assert_cmpint(calls, ==, 1); \
	} \
	g_hash_table_destroy(methods); \
}

/* nyx_battery_impl.c */
WRAPPER(nyx_battery_query_battery_status, nyx_battery_query_battery_status_function_t,
	NYX_DEVICE_BATTERY, NYX_BATTERY_QUERY_BATTERY_STATUS_MODULE_METHOD,
	(nyx_device_t *d, nyx_battery_status_t *a1),
	(a1 == (nyx_battery_status_t *) &places[1]),
	(handle, (nyx_battery_status_t *) &places[1]))
WRAPPER(nyx_battery_register_battery_status_callback, nyx_battery_register_battery_status_callback_function_t,
	NYX_DEVICE_BATTERY, NYX_BATTERY_REGISTER_BATTERY_STATUS_CALLBACK_MODULE_METHOD,
	(nyx_device_t *d, nyx_device_callback_function_t a1, void *a2),
	(a1 == a_callback && a2 == (void *) &places[2]),
	(handle, a_callback, (void *) &places[2]))
WRAPPER(nyx_battery_authenticate_battery, nyx_battery_authenticate_battery_function_t,
	NYX_DEVICE_BATTERY, NYX_BATTERY_AUTHENTICATE_BATTERY_MODULE_METHOD,
	(nyx_device_t *d, bool *a1),
	(a1 == (bool *) &places[1]),
	(handle, (bool *) &places[1]))
WRAPPER(nyx_battery_get_ctia_parameters, nyx_battery_get_ctia_parameters_function_t,
	NYX_DEVICE_BATTERY, NYX_BATTERY_GET_CTIA_PARAMETERS_MODULE_METHOD,
	(nyx_device_t *d, nyx_battery_ctia_t *a1),
	(a1 == (nyx_battery_ctia_t *) &places[1]),
	(handle, (nyx_battery_ctia_t *) &places[1]))
WRAPPER(nyx_battery_set_wakeup_percentage, nyx_battery_set_wakeup_percentage_function_t,
	NYX_DEVICE_BATTERY, NYX_BATTERY_SET_WAKEUP_PARAMETERS_MODULE_METHOD,
	(nyx_device_t *d, int32_t a1),
	(a1 == 101),
	(handle, 101))
WRAPPER(nyx_battery_set_fake_mode, nyx_battery_set_fake_mode_function_t,
	NYX_DEVICE_BATTERY, NYX_BATTERY_SET_FAKE_MODE_MODULE_METHOD,
	(nyx_device_t *d, bool a1),
	(a1 == true),
	(handle, true))
WRAPPER(nyx_battery_get_fake_mode, nyx_battery_get_fake_mode_function_t,
	NYX_DEVICE_BATTERY, NYX_BATTERY_GET_FAKE_MODE_MODULE_METHOD,
	(nyx_device_t *d, bool *a1),
	(a1 == (bool *) &places[1]),
	(handle, (bool *) &places[1]))
WRAPPER(nyx_battery_query_battery_count, nyx_battery_query_battery_count_function_t,
	NYX_DEVICE_BATTERY, NYX_BATTERY_QUERY_BATTERY_COUNT_MODULE_METHOD,
	(nyx_device_t *d, int32_t *a1),
	(a1 == (int32_t *) &places[1]),
	(handle, (int32_t *) &places[1]))
WRAPPER(nyx_battery_query_battery_info, nyx_battery_query_battery_info_function_t,
	NYX_DEVICE_BATTERY, NYX_BATTERY_QUERY_BATTERY_INFO_MODULE_METHOD,
	(nyx_device_t *d, int32_t a1, nyx_battery_info_t *a2),
	(a1 == 101 && a2 == (nyx_battery_info_t *) &places[2]),
	(handle, 101, (nyx_battery_info_t *) &places[2]))

/* nyx_cec_impl.c */
WRAPPER(nyx_cec_set_callback, nyx_cec_set_callback_function_t,
	NYX_DEVICE_CEC, NYX_CEC_SET_CALLBACK_MODULE_METHOD,
	(nyx_device_t *d, nyx_cec_callbacks_t *a1),
	(a1 == (nyx_cec_callbacks_t *) &places[1]),
	(handle, (nyx_cec_callbacks_t *) &places[1]))
WRAPPER(nyx_cec_send_command, nyx_cec_send_command_function_t,
	NYX_DEVICE_CEC, NYX_CEC_SEND_COMMAND_MODULE_METHOD,
	(nyx_device_t *d, nyx_cec_command_t *a1),
	(a1 == (nyx_cec_command_t *) &places[1]),
	(handle, (nyx_cec_command_t *) &places[1]))
WRAPPER(nyx_cec_get_physical_address, nyx_cec_get_physical_address_function_t,
	NYX_DEVICE_CEC, NYX_CEC_GET_PHYSICAL_ADDRESS_MODULE_METHOD,
	(nyx_device_t *d, char **a1),
	(a1 == (char **) &places[1]),
	(handle, (char **) &places[1]))
WRAPPER(nyx_cec_set_config, nyx_cec_set_config_function_t,
	NYX_DEVICE_CEC, NYX_CEC_SET_CONFIG_MODULE_METHOD,
	(nyx_device_t *d, char *a1, char *a2),
	(a1 == (char *) &places[1] && a2 == (char *) &places[2]),
	(handle, (char *) &places[1], (char *) &places[2]))
WRAPPER(nyx_cec_get_config, nyx_cec_get_config_function_t,
	NYX_DEVICE_CEC, NYX_CEC_GET_CONFIG_MODULE_METHOD,
	(nyx_device_t *d, char *a1, char **a2),
	(a1 == (char *) &places[1] && a2 == (char **) &places[2]),
	(handle, (char *) &places[1], (char **) &places[2]))
WRAPPER(nyx_cec_get_version, nyx_cec_get_version_function_t,
	NYX_DEVICE_CEC, NYX_CEC_GET_VERSION_MODULE_METHOD,
	(nyx_device_t *d, char **a1),
	(a1 == (char **) &places[1]),
	(handle, (char **) &places[1]))

/* nyx_charger_impl.c */
WRAPPER(nyx_charger_query_charger_status, nyx_charger_query_charger_status_function_t,
	NYX_DEVICE_CHARGER, NYX_CHARGER_QUERY_CHARGER_STATUS_MODULE_METHOD,
	(nyx_device_t *d, nyx_charger_status_t *a1),
	(a1 == (nyx_charger_status_t *) &places[1]),
	(handle, (nyx_charger_status_t *) &places[1]))
WRAPPER(nyx_charger_register_charger_status_callback, nyx_charger_register_charger_status_callback_function_t,
	NYX_DEVICE_CHARGER, NYX_CHARGER_REGISTER_CHARGER_STATUS_CALLBACK_MODULE_METHOD,
	(nyx_device_t *d, nyx_device_callback_function_t a1, void *a2),
	(a1 == a_callback && a2 == (void *) &places[2]),
	(handle, a_callback, (void *) &places[2]))
WRAPPER(nyx_charger_enable_charging, nyx_charger_enable_charging_function_t,
	NYX_DEVICE_CHARGER, NYX_CHARGER_ENABLE_CHARGING_MODULE_METHOD,
	(nyx_device_t *d, nyx_charger_status_t *a1),
	(a1 == (nyx_charger_status_t *) &places[1]),
	(handle, (nyx_charger_status_t *) &places[1]))
WRAPPER(nyx_charger_disable_charging, nyx_charger_disable_charging_function_t,
	NYX_DEVICE_CHARGER, NYX_CHARGER_DISABLE_CHARGING_MODULE_METHOD,
	(nyx_device_t *d, nyx_charger_status_t *a1),
	(a1 == (nyx_charger_status_t *) &places[1]),
	(handle, (nyx_charger_status_t *) &places[1]))
WRAPPER(nyx_charger_register_state_change_callback, nyx_charger_register_state_change_callback_function_t,
	NYX_DEVICE_CHARGER, NYX_CHARGER_REGISTER_STATE_CHANGE_CALLBACK_MODULE_METHOD,
	(nyx_device_t *d, nyx_device_callback_function_t a1, void *a2),
	(a1 == a_callback && a2 == (void *) &places[2]),
	(handle, a_callback, (void *) &places[2]))
WRAPPER(nyx_charger_query_charger_event, nyx_charger_query_charger_event_function_t,
	NYX_DEVICE_CHARGER, NYX_CHARGER_QUERY_CHARGER_EVENT_MODULE_METHOD,
	(nyx_device_t *d, nyx_charger_event_t *a1),
	(a1 == (nyx_charger_event_t *) &places[1]),
	(handle, (nyx_charger_event_t *) &places[1]))

/* nyx_device_impl.c */
WRAPPER(nyx_device_set_operating_mode, nyx_set_operating_mode_function_t,
	ANY_TYPE, NYX_SET_OPERATING_MODE_MODULE_METHOD,
	(nyx_device_t *d, nyx_operating_mode_t a1),
	(a1 == (nyx_operating_mode_t) 1),
	(handle, (nyx_operating_mode_t) 1))
WRAPPER(nyx_device_get_operating_mode, nyx_get_operating_mode_function_t,
	ANY_TYPE, NYX_GET_OPERATING_MODE_MODULE_METHOD,
	(nyx_device_t *d, nyx_operating_mode_t *a1),
	(a1 == (nyx_operating_mode_t *) &places[1]),
	(handle, (nyx_operating_mode_t *) &places[1]))
WRAPPER(nyx_device_get_event_source, nyx_get_event_source_function_t,
	ANY_TYPE, NYX_GET_EVENT_SOURCE_MODULE_METHOD,
	(nyx_device_t *d, int32_t *a1),
	(a1 == (int32_t *) &places[1]),
	(handle, (int32_t *) &places[1]))
WRAPPER(nyx_device_get_event, nyx_get_event_function_t,
	ANY_TYPE, NYX_GET_EVENT_MODULE_METHOD,
	(nyx_device_t *d, nyx_event_t **a1),
	(a1 == (nyx_event_t **) &places[1]),
	(handle, (nyx_event_handle_t *) &places[1]))
WRAPPER(nyx_device_release_event, nyx_release_event_function_t,
	ANY_TYPE, NYX_RELEASE_EVENT_MODULE_METHOD,
	(nyx_device_t *d, nyx_event_t *a1),
	(a1 == (nyx_event_t *) &places[1]),
	(handle, (nyx_event_handle_t) &places[1]))
WRAPPER(nyx_device_set_report_rate, nyx_set_report_rate_function_t,
	ANY_TYPE, NYX_SET_REPORT_RATE_MODULE_METHOD,
	(nyx_device_t *d, nyx_report_rate_t a1),
	(a1 == (nyx_report_rate_t) 1),
	(handle, (nyx_report_rate_t) 1))
WRAPPER(nyx_device_get_report_rate, nyx_get_report_rate_function_t,
	ANY_TYPE, NYX_GET_REPORT_RATE_MODULE_METHOD,
	(nyx_device_t *d, nyx_report_rate_t *a1),
	(a1 == (nyx_report_rate_t *) &places[1]),
	(handle, (nyx_report_rate_t *) &places[1]))
WRAPPER(nyx_device_set_property, nyx_set_property_function_t,
	ANY_TYPE, NYX_SET_PROPERTY_MODULE_METHOD,
	(nyx_device_t *d, const char *a1, void *a2),
	(a1 == (const char *) &places[1] && a2 == (void *) &places[2]),
	(handle, (const char *) &places[1], (void *) &places[2]))
WRAPPER(nyx_device_get_property, nyx_get_property_function_t,
	ANY_TYPE, NYX_GET_PROPERTY_MODULE_METHOD,
	(nyx_device_t *d, const char *a1, void **a2),
	(a1 == (const char *) &places[1] && a2 == (void **) &places[2]),
	(handle, (const char *) &places[1], (void **) &places[2]))

/* nyx_device_info_impl.c */
WRAPPER(nyx_device_info_get_info, nyx_device_info_get_info_function_t,
	NYX_DEVICE_DEVICE_INFO, NYX_DEVICE_INFO_GET_INFO_MODULE_METHOD,
	(nyx_device_t *d, nyx_device_info_type_t a1, char *a2, size_t a3),
	(a1 == (nyx_device_info_type_t) 1 && a2 == (char *) &places[2] && a3 == 103),
	(handle, (nyx_device_info_type_t) 1, (char *) &places[2], 103))
WRAPPER(nyx_device_info_query, nyx_device_info_query_function_t,
	NYX_DEVICE_DEVICE_INFO, NYX_DEVICE_INFO_QUERY_MODULE_METHOD,
	(nyx_device_t *d, nyx_device_info_type_t a1, const char **a2),
	(a1 == (nyx_device_info_type_t) 1 && a2 == (const char **) &places[2]),
	(handle, (nyx_device_info_type_t) 1, (const char **) &places[2]))

/* nyx_firmware_update_impl.c */
WRAPPER(nyx_firmware_update_query_current_version, nyx_firmware_update_query_current_version_function_t,
	NYX_DEVICE_FIRMWARE_UPDATE, NYX_FIRMWARE_UPDATE_QUERY_CURRENT_VERSION_MODULE_METHOD,
	(nyx_device_t *d, char **a1),
	(a1 == (char **) &places[1]),
	(handle, (char **) &places[1]))
WRAPPER(nyx_firmware_update_get_available_versions_iterator, nyx_firmware_update_get_available_versions_iterator_function_t,
	NYX_DEVICE_FIRMWARE_UPDATE, NYX_FIRMWARE_UPDATE_GET_AVAILABLE_VERSIONS_ITERATOR_MODULE_METHOD,
	(nyx_device_t *d, nyx_firmware_update_iterator_handle_t *a1),
	(a1 == (nyx_firmware_update_iterator_handle_t *) &places[1]),
	(handle, (nyx_firmware_update_iterator_handle_t *) &places[1]))
WRAPPER(nyx_firmware_update_get_next_available_version, nyx_firmware_update_get_next_available_version_function_t,
	NYX_DEVICE_FIRMWARE_UPDATE, NYX_FIRMWARE_UPDATE_GET_NEXT_AVAILABLE_VERSION_MODULE_METHOD,
	(nyx_device_t *d, nyx_firmware_update_iterator_handle_t a1,
	nyx_firmware_version_info_handle_t *a2),
	(a1 == (nyx_firmware_update_iterator_handle_t) &places[1] &&
	a2 == (nyx_firmware_version_info_handle_t *) &places[2]),
	(handle, (nyx_firmware_update_iterator_handle_t) &places[1],
	(nyx_firmware_version_info_handle_t *) &places[2]))
WRAPPER(nyx_firmware_update_release_available_versions_iterator, nyx_firmware_update_release_available_versions_iterator_function_t,
	NYX_DEVICE_FIRMWARE_UPDATE, NYX_FIRMWARE_UPDATE_RELEASE_AVAILABLE_VERSIONS_ITERATOR_MODULE_METHOD,
	(nyx_device_t *d, nyx_firmware_update_iterator_handle_t a1),
	(a1 == (nyx_firmware_update_iterator_handle_t) &places[1]),
	(handle, (nyx_firmware_update_iterator_handle_t) &places[1]))
WRAPPER(nyx_firmware_update_flash, nyx_firmware_update_flash_function_t,
	NYX_DEVICE_FIRMWARE_UPDATE, NYX_FIRMWARE_UPDATE_FLASH_MODULE_METHOD,
	(nyx_device_t *d, nyx_firmware_version_info_handle_t a1, bool a2, int32_t *a3,
	nyx_device_callback_function_t a4, void *a5),
	(a1 == (nyx_firmware_version_info_handle_t) &places[1] && a2 == true &&
	a3 == (int32_t *) &places[3] && a4 == a_callback && a5 == (void *) &places[5]),
	(handle, (nyx_firmware_version_info_handle_t) &places[1], true, (int32_t *) &places[3],
	a_callback, (void *) &places[5]))

/* nyx_gps_impl.c */
WRAPPER(nyx_gps_init, nyx_gps_init_function_t,
	NYX_DEVICE_GPS, NYX_GPS_INIT_MODULE_METHOD,
	(nyx_device_t *d, nyx_gps_callbacks_t *a1, nyx_gps_xtra_callbacks_t *a2,
	nyx_agps_callbacks_t *a3, nyx_gps_ni_callbacks_t *a4, nyx_agps_ril_callbacks_t *a5,
	nyx_gps_geofence_callbacks_t *a6),
	(a1 == (nyx_gps_callbacks_t *) &places[1] &&
	a2 == (nyx_gps_xtra_callbacks_t *) &places[2] &&
	a3 == (nyx_agps_callbacks_t *) &places[3] &&
	a4 == (nyx_gps_ni_callbacks_t *) &places[4] &&
	a5 == (nyx_agps_ril_callbacks_t *) &places[5] &&
	a6 == (nyx_gps_geofence_callbacks_t *) &places[6]),
	(handle, (nyx_gps_callbacks_t *) &places[1], (nyx_gps_xtra_callbacks_t *) &places[2],
	(nyx_agps_callbacks_t *) &places[3], (nyx_gps_ni_callbacks_t *) &places[4],
	(nyx_agps_ril_callbacks_t *) &places[5], (nyx_gps_geofence_callbacks_t *) &places[6]))
WRAPPER(nyx_gps_enable_mock, nyx_gps_enable_mock_function_t,
	NYX_DEVICE_GPS, NYX_GPS_ENABLE_MOCK_MODULE_METHOD,
	(nyx_device_t *d, int32_t a1),
	(a1 == 101),
	(handle, 101))
WRAPPER(nyx_gps_set_mock_latency, nyx_gps_set_mock_latency_function_t,
	NYX_DEVICE_GPS, NYX_GPS_SET_MOCK_LATENCY_MODULE_METHOD,
	(nyx_device_t *d, int32_t a1),
	(a1 == 101),
	(handle, 101))
WRAPPER(nyx_gps_providers_query, nyx_gps_providers_query_function_t,
	NYX_DEVICE_GPS, NYX_GPS_QUERY_PROVIDERS_MODULE_METHOD,
	(nyx_device_t *d, nyx_gps_providers_query_t a1, const char **a2),
	(a1 == (nyx_gps_providers_query_t) 1 && a2 == (const char **) &places[2]),
	(handle, (nyx_gps_providers_query_t) 1, (const char **) &places[2]))
WRAPPER(nyx_gps_start, nyx_gps_start_function_t,
	NYX_DEVICE_GPS, NYX_GPS_START_MODULE_METHOD,
	(nyx_device_t *d),
	(true),
	(handle))
WRAPPER(nyx_gps_stop, nyx_gps_stop_function_t,
	NYX_DEVICE_GPS, NYX_GPS_STOP_MODULE_METHOD,
	(nyx_device_t *d),
	(true),
	(handle))
WRAPPER(nyx_gps_cleanup, nyx_gps_cleanup_function_t,
	NYX_DEVICE_GPS, NYX_GPS_CLEANUP_MODULE_METHOD,
	(nyx_device_t *d),
	(true),
	(handle))
WRAPPER(nyx_gps_inject_time, nyx_gps_inject_time_function_t,
	NYX_DEVICE_GPS, NYX_GPS_INJECT_TIME_MODULE_METHOD,
	(nyx_device_t *d, int64_t a1, int64_t a2, int a3),
	(a1 == 101 && a2 == 102 && a3 == 103),
	(handle, 101, 102, 103))
WRAPPER(nyx_gps_inject_location, nyx_gps_inject_location_function_t,
	NYX_DEVICE_GPS, NYX_GPS_INJECT_LOCATION_MODULE_METHOD,
	(nyx_device_t *d, double a1, double a2, float a3),
	(a1 == 1.5 && a2 == 2.5 && a3 == 3.5),
	(handle, 1.5, 2.5, 3.5))
WRAPPER(nyx_gps_delete_aiding_data, nyx_gps_delete_aiding_data_function_t,
	NYX_DEVICE_GPS, NYX_GPS_DELETE_AIDING_DATA_MODULE_METHOD,
	(nyx_device_t *d, nyx_gps_aiding_data_t a1),
	(a1 == (nyx_gps_aiding_data_t) 1),
	(handle, (nyx_gps_aiding_data_t) 1))
WRAPPER(nyx_gps_set_position_mode, nyx_gps_set_position_mode_function_t,
	NYX_DEVICE_GPS, NYX_GPS_SET_POSITION_MODE_MODULE_METHOD,
	(nyx_device_t *d, nyx_gps_position_mode_t a1, nyx_gps_position_recurrence_t a2,
	uint32_t a3, uint32_t a4, uint32_t a5),
	(a1 == (nyx_gps_position_mode_t) 1 && a2 == (nyx_gps_position_recurrence_t) 2 &&
	a3 == 103 && a4 == 104 && a5 == 105),
	(handle, (nyx_gps_position_mode_t) 1, (nyx_gps_position_recurrence_t) 2, 103, 104, 105))
WRAPPER(nyx_gps_inject_extra_cmd, nyx_gps_inject_extra_cmd_function_t,
	NYX_DEVICE_GPS, NYX_GPS_INJECT_EXTRA_CMD_MODULE_METHOD,
	(nyx_device_t *d, char *a1, int a2),
	(a1 == (char *) &places[1] && a2 == 102),
	(handle, (char *) &places[1], 102))
WRAPPER(nyx_gps_inject_xtra_data, nyx_gps_inject_xtra_data_function_t,
	NYX_DEVICE_GPS, NYX_GPS_INJECT_XTRA_DATA_MODULE_METHOD,
	(nyx_device_t *d, char *a1, int a2),
	(a1 == (char *) &places[1] && a2 == 102),
	(handle, (char *) &places[1], 102))
WRAPPER(nyx_gps_data_conn_open, nyx_gps_data_conn_open_function_t,
	NYX_DEVICE_GPS, NYX_GPS_DATA_CONN_OPEN_MODULE_METHOD,
	(nyx_device_t *d, nyx_agps_type_t a1, const char *a2, nyx_agps_bearer_type_t a3),
	(a1 == (nyx_agps_type_t) 1 && a2 == (const char *) &places[2] &&
	a3 == (nyx_agps_bearer_type_t) 3),
	(handle, (nyx_agps_type_t) 1, (const char *) &places[2], (nyx_agps_bearer_type_t) 3))
WRAPPER(nyx_gps_data_conn_closed, nyx_gps_data_conn_closed_function_t,
	NYX_DEVICE_GPS, NYX_GPS_DATA_CONN_CLOSED_MODULE_METHOD,
	(nyx_device_t *d, nyx_agps_type_t a1),
	(a1 == (nyx_agps_type_t) 1),
	(handle, (nyx_agps_type_t) 1))
WRAPPER(nyx_gps_data_conn_failed, nyx_gps_data_conn_failed_function_t,
	NYX_DEVICE_GPS, NYX_GPS_DATA_CONN_FAILED_MODULE_METHOD,
	(nyx_device_t *d, nyx_agps_type_t a1),
	(a1 == (nyx_agps_type_t) 1),
	(handle, (nyx_agps_type_t) 1))
WRAPPER(nyx_gps_set_server, nyx_gps_set_server_function_t,
	NYX_DEVICE_GPS, NYX_GPS_SET_SERVER_MODULE_METHOD,
	(nyx_device_t *d, nyx_agps_type_t a1, const char *a2, int a3),
	(a1 == (nyx_agps_type_t) 1 && a2 == (const char *) &places[2] && a3 == 103),
	(handle, (nyx_agps_type_t) 1, (const char *) &places[2], 103))
WRAPPER(nyx_gps_send_ni_response, nyx_gps_send_ni_response_function_t,
	NYX_DEVICE_GPS, NYX_GPS_SEND_NI_RESPONSE_MODULE_METHOD,
	(nyx_device_t *d, int a1, nyx_gps_ni_user_response_type_t a2),
	(a1 == 101 && a2 == (nyx_gps_ni_user_response_type_t) 2),
	(handle, 101, (nyx_gps_ni_user_response_type_t) 2))
WRAPPER(nyx_gps_set_ref_location, nyx_gps_set_ref_location_function_t,
	NYX_DEVICE_GPS, NYX_GPS_SET_REF_LOCATION_MODULE_METHOD,
	(nyx_device_t *d, const nyx_agps_ref_location_t *a1, size_t a2),
	(a1 == (const nyx_agps_ref_location_t *) &places[1] && a2 == 102),
	(handle, (const nyx_agps_ref_location_t *) &places[1], 102))
WRAPPER(nyx_gps_set_set_id, nyx_gps_set_set_id_function_t,
	NYX_DEVICE_GPS, NYX_GPS_SET_SET_ID_MODULE_METHOD,
	(nyx_device_t *d, nyx_agps_set_id_type_t a1, const char *a2),
	(a1 == (nyx_agps_set_id_type_t) 1 && a2 == (const char *) &places[2]),
	(handle, (nyx_agps_set_id_type_t) 1, (const char *) &places[2]))
WRAPPER(nyx_gps_send_ni_message, nyx_gps_send_ni_message_function_t,
	NYX_DEVICE_GPS, NYX_GPS_SEND_NI_MESSAGE_MODULE_METHOD,
	(nyx_device_t *d, uint8_t *a1, size_t a2),
	(a1 == (uint8_t *) &places[1] && a2 == 102),
	(handle, (uint8_t *) &places[1], 102))
WRAPPER(nyx_gps_update_network_state, nyx_gps_update_network_state_function_t,
	NYX_DEVICE_GPS, NYX_GPS_UPDATE_NETWORK_STATE_MODULE_METHOD,
	(nyx_device_t *d, int a1, int a2, int a3, const char *a4),
	(a1 == 101 && a2 == 102 && a3 == 103 && a4 == (const char *) &places[4]),
	(handle, 101, 102, 103, (const char *) &places[4]))
WRAPPER(nyx_gps_update_network_availability, nyx_gps_update_network_availability_function_t,
	NYX_DEVICE_GPS, NYX_GPS_UPDATE_NETWORK_AVAILABILITY_MODULE_METHOD,
	(nyx_device_t *d, int a1, const char *a2),
	(a1 == 101 && a2 == (const char *) &places[2]),
	(handle, 101, (const char *) &places[2]))
WRAPPER(nyx_gps_add_geofence_area, nyx_gps_add_geofence_area_function_t,
	NYX_DEVICE_GPS, NYX_GPS_ADD_GEOFENCE_AREA_MODULE_METHOD,
	(nyx_device_t *d, int32_t a1, double a2, double a3, double a4, int a5, int a6, int a7,
	int a8),
	(a1 == 101 && a2 == 2.5 && a3 == 3.5 && a4 == 4.5 && a5 == 105 && a6 == 106 &&
	a7 == 107 && a8 == 108),
	(handle, 101, 2.5, 3.5, 4.5, 105, 106, 107, 108))
WRAPPER(nyx_gps_remove_geofence_area, nyx_gps_remove_geofence_area_function_t,
	NYX_DEVICE_GPS, NYX_GPS_REMOVE_GEOFENCE_AREA_MODULE_METHOD,
	(nyx_device_t *d, int32_t a1),
	(a1 == 101),
	(handle, 101))
WRAPPER(nyx_gps_pause_geofence, nyx_gps_pause_geofence_function_t,
	NYX_DEVICE_GPS, NYX_GPS_PAUSE_GEOFENCE_MODULE_METHOD,
	(nyx_device_t *d, int32_t a1),
	(a1 == 101),
	(handle, 101))
WRAPPER(nyx_gps_resume_geofence, nyx_gps_resume_geofence_function_t,
	NYX_DEVICE_GPS, NYX_GPS_RESUME_GEOFENCE_MODULE_METHOD,
	(nyx_device_t *d, int32_t a1, int a2),
	(a1 == 101 && a2 == 102),
	(handle, 101, 102))
WRAPPER(nyx_gps_init_xtra_client, nyx_gps_init_xtra_client_function_t,
	NYX_DEVICE_GPS, NYX_GPS_INIT_XTRA_CLIENT_MODULE_METHOD,
	(nyx_device_t *d, nyx_gps_xtra_client_config_t *a1,
	nyx_gps_xtra_client_callbacks_t *a2),
	(a1 == (nyx_gps_xtra_client_config_t *) &places[1] &&
	a2 == (nyx_gps_xtra_client_callbacks_t *) &places[2]),
	(handle, (nyx_gps_xtra_client_config_t *) &places[1],
	(nyx_gps_xtra_client_callbacks_t *) &places[2]))
WRAPPER(nyx_gps_stop_xtra_client, nyx_gps_stop_xtra_client_function_t,
	NYX_DEVICE_GPS, NYX_GPS_STOP_XTRA_CLIENT_MODULE_METHOD,
	(nyx_device_t *d),
	(true),
	(handle))
WRAPPER(nyx_gps_download_xtra_data, nyx_gps_download_xtra_data_function_t,
	NYX_DEVICE_GPS, NYX_GPS_DOWNLOAD_XTRA_DATA_MODULE_METHOD,
	(nyx_device_t *d),
	(true),
	(handle))
WRAPPER(nyx_gps_download_ntp_time, nyx_gps_download_ntp_time_function_t,
	NYX_DEVICE_GPS, NYX_GPS_DOWNLOAD_NTP_TIME_MODULE_METHOD,
	(nyx_device_t *d),
	(true),
	(handle))
WRAPPER(nyx_gps_get_debug_data, nyx_gps_get_debug_data_function_t,
	NYX_DEVICE_GPS, NYX_GPS_GET_DEBUG_DATA_MODULE_METHOD,
	(nyx_device_t *d, char *a1, size_t a2),
	(a1 == (char *) &places[1] && a2 == 102),
	(handle, (char *) &places[1], 102))
WRAPPER(nyx_gps_set_nfw_callback, nyx_gps_set_nfw_callback_function_t,
	NYX_DEVICE_GPS, NYX_GPS_SET_NFW_CALLBACK_MODULE_METHOD,
	(nyx_device_t *d, nyx_gps_nfw_callbacks_t *a1),
	(a1 == (nyx_gps_nfw_callbacks_t *) &places[1]),
	(handle, (nyx_gps_nfw_callbacks_t *) &places[1]))

/* nyx_haptics_impl.c */
WRAPPER(nyx_haptics_vibrate, nyx_haptics_vibrate_function_t,
	NYX_DEVICE_HAPTICS, NYX_HAPTICS_VIBRATE_MODULE_METHOD,
	(nyx_device_t *d, nyx_haptics_configuration_t a1),
	(a1.period == vibration.period && a1.type == vibration.type),
	(handle, vibration))
WRAPPER(nyx_haptics_cancel, nyx_haptics_cancel_function_t,
	NYX_DEVICE_HAPTICS, NYX_HAPTICS_CANCEL_MODULE_METHOD,
	(nyx_device_t *d, int32_t a1),
	(a1 == 101),
	(handle, 101))
WRAPPER(nyx_haptics_cancel_all, nyx_haptics_cancel_all_function_t,
	NYX_DEVICE_HAPTICS, NYX_HAPTICS_CANCEL_ALL_MODULE_METHOD,
	(nyx_device_t *d),
	(true),
	(handle))

/* nyx_led_controller_impl.c */
WRAPPER(nyx_led_controller_execute_effect, nyx_led_controller_execute_effect_function_t,
	NYX_DEVICE_LED_CONTROLLER, NYX_LED_CONTROLLER_EXECUTE_EFFECT_MODULE_METHOD,
	(nyx_device_t *d, nyx_led_controller_effect_t a1),
	(a1.required.led == effect.required.led && a1.backlight.callback_context == effect.backlight.callback_context),
	(handle, effect))
WRAPPER(nyx_led_controller_stop, nyx_led_controller_stop_function_t,
	NYX_DEVICE_LED_CONTROLLER, NYX_LED_CONTROLLER_STOP_MODULE_METHOD,
	(nyx_device_t *d, nyx_led_controller_led_t a1),
	(a1 == (nyx_led_controller_led_t) 1),
	(handle, (nyx_led_controller_led_t) 1))
WRAPPER(nyx_led_controller_get_state, nyx_led_controller_get_state_function_t,
	NYX_DEVICE_LED_CONTROLLER, NYX_LED_CONTROLLER_GET_STATE_MODULE_METHOD,
	(nyx_device_t *d, nyx_led_controller_led_t a1, nyx_led_controller_state_t *a2),
	(a1 == (nyx_led_controller_led_t) 1 && a2 == (nyx_led_controller_state_t *) &places[2]),
	(handle, (nyx_led_controller_led_t) 1, (nyx_led_controller_state_t *) &places[2]))
WRAPPER(nyx_led_controller_set_abl_state, nyx_led_controller_set_abl_state_function_t,
	NYX_DEVICE_LED_CONTROLLER, NYX_LED_CONTROLLER_SET_ABL_STATE_MODULE_METHOD,
	(nyx_device_t *d, nyx_led_controller_led_t a1, nyx_led_controller_abl_state_t a2),
	(a1 == (nyx_led_controller_led_t) 1 && a2 == (nyx_led_controller_abl_state_t) 2),
	(handle, (nyx_led_controller_led_t) 1, (nyx_led_controller_abl_state_t) 2))
WRAPPER(nyx_led_controller_set_mode, nyx_led_controller_set_mode_function_t,
	NYX_DEVICE_LED_CONTROLLER, NYX_LED_CONTROLLER_SET_MODE_MODULE_METHOD,
	(nyx_device_t *d, nyx_led_controller_mode_t a1),
	(a1 == (nyx_led_controller_mode_t) 1),
	(handle, (nyx_led_controller_mode_t) 1))

/* nyx_led_impl.c */
WRAPPER(nyx_led_set_brightness, nyx_led_set_brightness_function_t,
	NYX_DEVICE_LED, NYX_LED_SET_BRIGHTNESS_MODULE_METHOD,
	(nyx_device_t *d, int32_t a1),
	(a1 == 101),
	(handle, 101))
WRAPPER(nyx_led_get_brightness, nyx_led_get_brightness_function_t,
	NYX_DEVICE_LED, NYX_LED_GET_BRIGHTNESS_MODULE_METHOD,
	(nyx_device_t *d, int32_t *a1),
	(a1 == (int32_t *) &places[1]),
	(handle, (int32_t *) &places[1]))

/* nyx_mass_storage_mode_impl.c */
WRAPPER(nyx_mass_storage_mode_set_mode, nyx_mass_storage_mode_set_mode_function_t,
	NYX_DEVICE_MASS_STORAGE_MODE, NYX_MASS_STORAGE_MODE_SET_MODE_MODULE_METHOD,
	(nyx_device_t *d, nyx_mass_storage_mode_action_t a1,
	nyx_mass_storage_mode_return_code_t *a2),
	(a1 == (nyx_mass_storage_mode_action_t) 1 &&
	a2 == (nyx_mass_storage_mode_return_code_t *) &places[2]),
	(handle, (nyx_mass_storage_mode_action_t) 1,
	(nyx_mass_storage_mode_return_code_t *) &places[2]))
WRAPPER(nyx_mass_storage_mode_get_state, nyx_mass_storage_mode_get_state_function_t,
	NYX_DEVICE_MASS_STORAGE_MODE, NYX_MASS_STORAGE_MODE_GET_STATE_MODULE_METHOD,
	(nyx_device_t *d, nyx_mass_storage_mode_state_t *a1),
	(a1 == (nyx_mass_storage_mode_state_t *) &places[1]),
	(handle, (nyx_mass_storage_mode_state_t *) &places[1]))
WRAPPER(nyx_mass_storage_mode_register_change_callback, nyx_mass_storage_mode_register_change_callback_function_t,
	NYX_DEVICE_MASS_STORAGE_MODE, NYX_MASS_STORAGE_MODE_REGISTER_CHANGE_CALLBACK_MODULE_METHOD,
	(nyx_device_t *d, nyx_device_callback_function_t a1, void *a2),
	(a1 == a_callback && a2 == (void *) &places[2]),
	(handle, a_callback, (void *) &places[2]))

/* nyx_os_info_impl.c */
WRAPPER(nyx_os_info_query, nyx_os_info_query_function_t,
	NYX_DEVICE_OS_INFO, NYX_OS_INFO_QUERY_MODULE_METHOD,
	(nyx_device_t *d, nyx_os_info_query_t a1, const char **a2),
	(a1 == (nyx_os_info_query_t) 1 && a2 == (const char **) &places[2]),
	(handle, (nyx_os_info_query_t) 1, (const char **) &places[2]))

/* nyx_security2_impl.c */
WRAPPER(nyx_security2_create_aes_key, nyx_security2_create_aes_key_function_t,
	NYX_DEVICE_SECURITY2, NYX_SECURITY2_CREATE_AES_KEY_MODULE_METHOD,
	(nyx_device_t *d, int a1, unsigned char *a2),
	(a1 == 101 && a2 == (unsigned char *) &places[2]),
	(handle, 101, (unsigned char *) &places[2]))
WRAPPER(nyx_security2_crypt_aes, nyx_security2_crypt_aes_function_t,
	NYX_DEVICE_SECURITY2, NYX_SECURITY2_CRYPT_AES_MODULE_METHOD,
	(nyx_device_t *d, const unsigned char *a1, int a2, nyx_security_block_mode_t a3,
	int a4, const unsigned char *a5, int a6, unsigned char *a7, int *a8,
	const unsigned char *a9, int a10, nyx_security_padding_t a11, unsigned char *a12,
	int a13),
	(a1 == (const unsigned char *) &places[1] && a2 == 102 &&
	a3 == (nyx_security_block_mode_t) 3 && a4 == 104 &&
	a5 == (const unsigned char *) &places[5] && a6 == 106 &&
	a7 == (unsigned char *) &places[7] && a8 == (int *) &places[8] &&
	a9 == (const unsigned char *) &places[9] && a10 == 110 &&
	a11 == (nyx_security_padding_t) 11 && a12 == (unsigned char *) &places[12] &&
	a13 == 113),
	(handle, (const unsigned char *) &places[1], 102, (nyx_security_block_mode_t) 3, 104,
	(const unsigned char *) &places[5], 106, (unsigned char *) &places[7],
	(int *) &places[8], (const unsigned char *) &places[9], 110,
	(nyx_security_padding_t) 11, (unsigned char *) &places[12], 113))
WRAPPER(nyx_security2_crypt_aes_simple, nyx_security2_crypt_aes_simple_function_t,
	NYX_DEVICE_SECURITY2, NYX_SECURITY2_CRYPT_AES_SIMPLE_MODULE_METHOD,
	(nyx_device_t *d, const unsigned char *a1, int a2, nyx_security_block_mode_t a3,
	int a4, const unsigned char *a5, int a6, unsigned char *a7, int *a8),
	(a1 == (const unsigned char *) &places[1] && a2 == 102 &&
	a3 == (nyx_security_block_mode_t) 3 && a4 == 104 &&
	a5 == (const unsigned char *) &places[5] && a6 == 106 &&
	a7 == (unsigned char *) &places[7] && a8 == (int *) &places[8]),
	(handle, (const unsigned char *) &places[1], 102, (nyx_security_block_mode_t) 3, 104,
	(const unsigned char *) &places[5], 106, (unsigned char *) &places[7],
	(int *) &places[8]))
WRAPPER(nyx_security2_create_rsa_key, nyx_security2_create_rsa_key_function_t,
	NYX_DEVICE_SECURITY2, NYX_SECURITY2_CREATE_RSA_KEY_MODULE_METHOD,
	(nyx_device_t *d, int a1, unsigned char *a2, int *a3, unsigned char *a4, int *a5),
	(a1 == 101 && a2 == (unsigned char *) &places[2] && a3 == (int *) &places[3] &&
	a4 == (unsigned char *) &places[4] && a5 == (int *) &places[5]),
	(handle, 101, (unsigned char *) &places[2], (int *) &places[3],
	(unsigned char *) &places[4], (int *) &places[5]))
WRAPPER(nyx_security2_crypt_rsa, nyx_security2_crypt_rsa_function_t,
	NYX_DEVICE_SECURITY2, NYX_SECURITY2_CRYPT_RSA_MODULE_METHOD,
	(nyx_device_t *d, const unsigned char *a1, int a2, nyx_security_rsa_operation_t a3,
	const unsigned char *a4, int a5, unsigned char *a6, int *a7),
	(a1 == (const unsigned char *) &places[1] && a2 == 102 &&
	a3 == (nyx_security_rsa_operation_t) 3 && a4 == (const unsigned char *) &places[4] &&
	a5 == 105 && a6 == (unsigned char *) &places[6] && a7 == (int *) &places[7]),
	(handle, (const unsigned char *) &places[1], 102, (nyx_security_rsa_operation_t) 3,
	(const unsigned char *) &places[4], 105, (unsigned char *) &places[6],
	(int *) &places[7]))
WRAPPER(nyx_security2_create_des3_key, nyx_security2_create_des3_key_function_t,
	NYX_DEVICE_SECURITY2, NYX_SECURITY2_CREATE_3DES_KEY_MODULE_METHOD,
	(nyx_device_t *d, int a1, unsigned char *a2),
	(a1 == 101 && a2 == (unsigned char *) &places[2]),
	(handle, 101, (unsigned char *) &places[2]))
WRAPPER(nyx_security2_crypt_des3, nyx_security2_crypt_des3_function_t,
	NYX_DEVICE_SECURITY2, NYX_SECURITY2_CRYPT_3DES_MODULE_METHOD,
	(nyx_device_t *d, const unsigned char *a1, nyx_security_block_mode_t a2, int a3,
	const unsigned char *a4, int a5, unsigned char *a6, int *a7, const unsigned char *a8,
	int a9, nyx_security_padding_t a10, unsigned char *a11, int a12),
	(a1 == (const unsigned char *) &places[1] && a2 == (nyx_security_block_mode_t) 2 &&
	a3 == 103 && a4 == (const unsigned char *) &places[4] && a5 == 105 &&
	a6 == (unsigned char *) &places[6] && a7 == (int *) &places[7] &&
	a8 == (const unsigned char *) &places[8] && a9 == 109 &&
	a10 == (nyx_security_padding_t) 10 && a11 == (unsigned char *) &places[11] &&
	a12 == 112),
	(handle, (const unsigned char *) &places[1], (nyx_security_block_mode_t) 2, 103,
	(const unsigned char *) &places[4], 105, (unsigned char *) &places[6],
	(int *) &places[7], (const unsigned char *) &places[8], 109,
	(nyx_security_padding_t) 10, (unsigned char *) &places[11], 112))
WRAPPER(nyx_security2_crypt_des3_simple, nyx_security2_crypt_des3_simple_function_t,
	NYX_DEVICE_SECURITY2, NYX_SECURITY2_CRYPT_3DES_SIMPLE_MODULE_METHOD,
	(nyx_device_t *d, const unsigned char *a1, nyx_security_block_mode_t a2, int a3,
	const unsigned char *a4, int a5, unsigned char *a6, int *a7),
	(a1 == (const unsigned char *) &places[1] && a2 == (nyx_security_block_mode_t) 2 &&
	a3 == 103 && a4 == (const unsigned char *) &places[4] && a5 == 105 &&
	a6 == (unsigned char *) &places[6] && a7 == (int *) &places[7]),
	(handle, (const unsigned char *) &places[1], (nyx_security_block_mode_t) 2, 103,
	(const unsigned char *) &places[4], 105, (unsigned char *) &places[6],
	(int *) &places[7]))
WRAPPER(nyx_security2_create_hmac_key, nyx_security2_create_hmac_key_function_t,
	NYX_DEVICE_SECURITY2, NYX_SECURITY2_CREATE_HMAC_KEY_MODULE_METHOD,
	(nyx_device_t *d, int a1, unsigned char *a2),
	(a1 == 101 && a2 == (unsigned char *) &places[2]),
	(handle, 101, (unsigned char *) &places[2]))
WRAPPER(nyx_security2_hmac, nyx_security2_hmac_function_t,
	NYX_DEVICE_SECURITY2, NYX_SECURITY2_HMAC_MODULE_METHOD,
	(nyx_device_t *d, const unsigned char *a1, int a2, const unsigned char *a3, int a4,
	unsigned char *a5, int *a6),
	(a1 == (const unsigned char *) &places[1] && a2 == 102 &&
	a3 == (const unsigned char *) &places[3] && a4 == 104 &&
	a5 == (unsigned char *) &places[5] && a6 == (int *) &places[6]),
	(handle, (const unsigned char *) &places[1], 102, (const unsigned char *) &places[3],
	104, (unsigned char *) &places[5], (int *) &places[6]))

/* nyx_security_impl.c */
WRAPPER(nyx_security_create_aes_key, nyx_security_create_aes_key_function_t,
	NYX_DEVICE_SECURITY, NYX_SECURITY_CREATE_AES_KEY_MODULE_METHOD,
	(nyx_device_t *d, int a1, int *a2),
	(a1 == 101 && a2 == (int *) &places[2]),
	(handle, 101, (int *) &places[2]))
WRAPPER(nyx_security_crypt_aes, nyx_security_crypt_aes_function_t,
	NYX_DEVICE_SECURITY, NYX_SECURITY_CRYPT_AES_MODULE_METHOD,
	(nyx_device_t *d, int a1, nyx_security_aes_block_mode_t a2, int a3, const char *a4,
	int a5, char *a6, int *a7, int *a8),
	(a1 == 101 && a2 == (nyx_security_aes_block_mode_t) 2 && a3 == 103 &&
	a4 == (const char *) &places[4] && a5 == 105 && a6 == (char *) &places[6] &&
	a7 == (int *) &places[7] && a8 == (int *) &places[8]),
	(handle, 101, (nyx_security_aes_block_mode_t) 2, 103, (const char *) &places[4], 105,
	(char *) &places[6], (int *) &places[7], (int *) &places[8]))
WRAPPER(nyx_security_create_rsa_key, nyx_security_create_rsa_key_function_t,
	NYX_DEVICE_SECURITY, NYX_SECURITY_CREATE_RSA_KEY_MODULE_METHOD,
	(nyx_device_t *d, int a1, int *a2),
	(a1 == 101 && a2 == (int *) &places[2]),
	(handle, 101, (int *) &places[2]))
WRAPPER(nyx_security_crypt_rsa, nyx_security_crypt_rsa_function_t,
	NYX_DEVICE_SECURITY, NYX_SECURITY_CRYPT_RSA_MODULE_METHOD,
	(nyx_device_t *d, int a1, int a2, const char *a3, int a4, char *a5, int *a6),
	(a1 == 101 && a2 == 102 && a3 == (const char *) &places[3] && a4 == 104 &&
	a5 == (char *) &places[5] && a6 == (int *) &places[6]),
	(handle, 101, 102, (const char *) &places[3], 104, (char *) &places[5],
	(int *) &places[6]))
WRAPPER(nyx_security_init_hash, nyx_security_init_hash_function_t,
	NYX_DEVICE_SECURITY, NYX_SECURITY_INIT_HASH_MODULE_METHOD,
	(nyx_device_t *d, const char *a1),
	(a1 == (const char *) &places[1]),
	(handle, (const char *) &places[1]))
WRAPPER(nyx_security_update_hash, nyx_security_update_hash_function_t,
	NYX_DEVICE_SECURITY, NYX_SECURITY_UPDATE_HASH_MODULE_METHOD,
	(nyx_device_t *d, const char *a1, int a2),
	(a1 == (const char *) &places[1] && a2 == 102),
	(handle, (const char *) &places[1], 102))
WRAPPER(nyx_security_finalize_hash, nyx_security_finalize_hash_function_t,
	NYX_DEVICE_SECURITY, NYX_SECURITY_FINALIZE_HASH_MODULE_METHOD,
	(nyx_device_t *d, char *a1),
	(a1 == (char *) &places[1]),
	(handle, (char *) &places[1]))
WRAPPER(nyx_security_finalize_and_save_hash, nyx_security_finalize_and_save_hash_function_t,
	NYX_DEVICE_SECURITY, NYX_SECURITY_FINALIZE_AND_SAVE_HASH_MODULE_METHOD,
	(nyx_device_t *d, int *a1),
	(a1 == (int *) &places[1]),
	(handle, (int *) &places[1]))
WRAPPER(nyx_security_load_hash, nyx_security_load_hash_function_t,
	NYX_DEVICE_SECURITY, NYX_SECURITY_LOAD_HASH_MODULE_METHOD,
	(nyx_device_t *d, const char *a1, int a2, char *a3),
	(a1 == (const char *) &places[1] && a2 == 102 && a3 == (char *) &places[3]),
	(handle, (const char *) &places[1], 102, (char *) &places[3]))
WRAPPER(nyx_security_save_certificate, nyx_security_save_certificate_function_t,
	NYX_DEVICE_SECURITY, NYX_SECURITY_SAVE_CERTIFICATE_MODULE_METHOD,
	(nyx_device_t *d, int *a1, const char *a2),
	(a1 == (int *) &places[1] && a2 == (const char *) &places[2]),
	(handle, (int *) &places[1], (const char *) &places[2]))
WRAPPER(nyx_security_load_certificate, nyx_security_load_certificate_function_t,
	NYX_DEVICE_SECURITY, NYX_SECURITY_LOAD_CERTIFICATE_MODULE_METHOD,
	(nyx_device_t *d, int a1, char **a2),
	(a1 == 101 && a2 == (char **) &places[2]),
	(handle, 101, (char **) &places[2]))

/* nyx_sensor_bearing_impl.c */
WRAPPER(nyx_sensor_bearing_get_location, nyx_bearing_get_location_function_t,
	ANY_TYPE, NYX_SENSOR_BEARING_GET_LOCATION_MODULE_METHOD,
	(nyx_device_t *d, nyx_sensor_bearing_location_t *a1),
	(a1 == (nyx_sensor_bearing_location_t *) &places[1]),
	(handle, (nyx_sensor_bearing_location_t *) &places[1]))
WRAPPER(nyx_sensor_bearing_set_location, nyx_bearing_set_location_function_t,
	ANY_TYPE, NYX_SENSOR_BEARING_SET_LOCATION_MODULE_METHOD,
	(nyx_device_t *d, const nyx_sensor_bearing_location_t *a1),
	(a1 == (const nyx_sensor_bearing_location_t *) &places[1]),
	(handle, (const nyx_sensor_bearing_location_t *) &places[1]))

/* nyx_sensor_orientation_impl.c */
WRAPPER(nyx_sensor_orientation_get_threshold, nyx_orientation_get_threshold_function_t,
	ANY_TYPE, NYX_SENSOR_ORIENTATION_GET_THRESHOLD_MODULE_METHOD,
	(nyx_device_t *d, nyx_sensor_orientation_threshold_t *a1),
	(a1 == (nyx_sensor_orientation_threshold_t *) &places[1]),
	(handle, (nyx_sensor_orientation_threshold_t *) &places[1]))
WRAPPER(nyx_sensor_orientation_set_threshold, nyx_orientation_set_threshold_function_t,
	ANY_TYPE, NYX_SENSOR_ORIENTATION_SET_THRESHOLD_MODULE_METHOD,
	(nyx_device_t *d, const nyx_sensor_orientation_threshold_t *a1),
	(a1 == (const nyx_sensor_orientation_threshold_t *) &places[1]),
	(handle, (const nyx_sensor_orientation_threshold_t *) &places[1]))

/* nyx_system_impl.c */
WRAPPER(nyx_system_set_alarm, nyx_system_set_alarm_function_t,
	NYX_DEVICE_SYSTEM, NYX_SYSTEM_SET_ALARM_MODULE_METHOD,
	(nyx_device_t *d, time_t a1, nyx_device_callback_function_t a2, void *a3),
	(a1 == 101 && a2 == a_callback && a3 == (void *) &places[3]),
	(handle, 101, a_callback, (void *) &places[3]))
WRAPPER(nyx_system_query_next_alarm, nyx_system_query_rtc_time_function_t,
	NYX_DEVICE_SYSTEM, NYX_SYSTEM_QUERY_NEXT_ALARM_MODULE_METHOD,
	(nyx_device_t *d, time_t *a1),
	(a1 == (time_t *) &places[1]),
	(handle, (time_t *) &places[1]))
WRAPPER(nyx_system_query_rtc_time, nyx_system_query_rtc_time_function_t,
	NYX_DEVICE_SYSTEM, NYX_SYSTEM_QUERY_RTC_TIME_MODULE_METHOD,
	(nyx_device_t *d, time_t *a1),
	(a1 == (time_t *) &places[1]),
	(handle, (time_t *) &places[1]))
WRAPPER(nyx_system_suspend, nyx_system_suspend_function_t,
	NYX_DEVICE_SYSTEM, NYX_SYSTEM_SUSPEND_MODULE_METHOD,
	(nyx_device_t *d, bool *a1),
	(a1 == (bool *) &places[1]),
	(handle, (bool *) &places[1]))
WRAPPER(nyx_system_suspend_async, nyx_system_suspend_async_function_t,
	NYX_DEVICE_SYSTEM, NYX_SYSTEM_SUSPEND_ASYNC_MODULE_METHOD,
	(nyx_device_t *d, bool *a1),
	(a1 == (bool *) &places[1]),
	(handle, (bool *) &places[1]))
WRAPPER(nyx_system_resume, nyx_system_resume_function_t,
	NYX_DEVICE_SYSTEM, NYX_SYSTEM_RESUME_MODULE_METHOD,
	(nyx_device_t *d, bool *a1),
	(a1 == (bool *) &places[1]),
	(handle, (bool *) &places[1]))
WRAPPER(nyx_system_shutdown, nyx_system_shutdown_function_t,
	NYX_DEVICE_SYSTEM, NYX_SYSTEM_SHUTDOWN_MODULE_METHOD,
	(nyx_device_t *d, nyx_system_shutdown_type_t a1, const char *a2),
	(a1 == (nyx_system_shutdown_type_t) 1 && a2 == (const char *) &places[2]),
	(handle, (nyx_system_shutdown_type_t) 1, (const char *) &places[2]))
WRAPPER(nyx_system_cpu_boost_mode, nyx_system_cpu_boost_mode_function_t,
	NYX_DEVICE_SYSTEM, NYX_SYSTEM_CPU_BOOST_MODE_MODULE_METHOD,
	(nyx_device_t *d, const char *a1),
	(a1 == (const char *) &places[1]),
	(handle, (const char *) &places[1]))
WRAPPER(nyx_system_cpu_normal_mode, nyx_system_cpu_normal_mode_function_t,
	NYX_DEVICE_SYSTEM, NYX_SYSTEM_CPU_NORMAL_MODE_MODULE_METHOD,
	(nyx_device_t *d, const char *a1),
	(a1 == (const char *) &places[1]),
	(handle, (const char *) &places[1]))
WRAPPER(nyx_system_reboot, nyx_system_reboot_function_t,
	NYX_DEVICE_SYSTEM, NYX_SYSTEM_REBOOT_MODULE_METHOD,
	(nyx_device_t *d, nyx_system_shutdown_type_t a1, const char *a2),
	(a1 == (nyx_system_shutdown_type_t) 1 && a2 == (const char *) &places[2]),
	(handle, (nyx_system_shutdown_type_t) 1, (const char *) &places[2]))
WRAPPER(nyx_system_erase_partition, nyx_system_erase_partition_function_t,
	NYX_DEVICE_SYSTEM, NYX_SYSTEM_ERASE_PARTITION_MODULE_METHOD,
	(nyx_device_t *d, nyx_system_erase_type_t a1),
	(a1 == (nyx_system_erase_type_t) 1),
	(handle, (nyx_system_erase_type_t) 1))

/* nyx_touchpanel_impl.c */
WRAPPER(nyx_touchpanel_set_active_scan_rate, nyx_set_scan_rate_function_t,
	ANY_TYPE, NYX_TOUCHPANEL_SET_ACTIVE_SCAN_RATE_MODULE_METHOD,
	(nyx_device_t *d, uint32_t a1),
	(a1 == 101),
	(handle, 101))
WRAPPER(nyx_touchpanel_get_active_scan_rate, nyx_get_scan_rate_function_t,
	ANY_TYPE, NYX_TOUCHPANEL_GET_ACTIVE_SCAN_RATE_MODULE_METHOD,
	(nyx_device_t *d, uint32_t *a1),
	(a1 == (uint32_t *) &places[1]),
	(handle, (uint32_t *) &places[1]))
WRAPPER(nyx_touchpanel_set_idle_scan_rate, nyx_set_scan_rate_function_t,
	ANY_TYPE, NYX_TOUCHPANEL_SET_IDLE_SCAN_RATE_MODULE_METHOD,
	(nyx_device_t *d, uint32_t a1),
	(a1 == 101),
	(handle, 101))
WRAPPER(nyx_touchpanel_get_idle_scan_rate, nyx_get_scan_rate_function_t,
	ANY_TYPE, NYX_TOUCHPANEL_GET_IDLE_SCAN_RATE_MODULE_METHOD,
	(nyx_device_t *d, uint32_t *a1),
	(a1 == (uint32_t *) &places[1]),
	(handle, (uint32_t *) &places[1]))
WRAPPER(nyx_touchpanel_set_mode, nyx_set_int_function_t,
	ANY_TYPE, NYX_TOUCHPANEL_SET_MODE_MODULE_METHOD,
	(nyx_device_t *d, int32_t a1),
	(a1 == 101),
	(handle, 101))
WRAPPER(nyx_touchpanel_get_mode, nyx_get_int_function_t,
	ANY_TYPE, NYX_TOUCHPANEL_GET_MODE_MODULE_METHOD,
	(nyx_device_t *d, int32_t *a1),
	(a1 == (int32_t *) &places[1]),
	(handle, (int32_t *) &places[1]))

#define ADD(name) g_test_add_func("/wrappers/" #name, test_##name)

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	ADD(nyx_battery_query_battery_status);
	ADD(nyx_battery_register_battery_status_callback);
	ADD(nyx_battery_authenticate_battery);
	ADD(nyx_battery_get_ctia_parameters);
	ADD(nyx_battery_set_wakeup_percentage);
	ADD(nyx_battery_set_fake_mode);
	ADD(nyx_battery_get_fake_mode);
	ADD(nyx_battery_query_battery_count);
	ADD(nyx_battery_query_battery_info);
	ADD(nyx_cec_set_callback);
	ADD(nyx_cec_send_command);
	ADD(nyx_cec_get_physical_address);
	ADD(nyx_cec_set_config);
	ADD(nyx_cec_get_config);
	ADD(nyx_cec_get_version);
	ADD(nyx_charger_query_charger_status);
	ADD(nyx_charger_register_charger_status_callback);
	ADD(nyx_charger_enable_charging);
	ADD(nyx_charger_disable_charging);
	ADD(nyx_charger_register_state_change_callback);
	ADD(nyx_charger_query_charger_event);
	ADD(nyx_device_set_operating_mode);
	ADD(nyx_device_get_operating_mode);
	ADD(nyx_device_get_event_source);
	ADD(nyx_device_get_event);
	ADD(nyx_device_release_event);
	ADD(nyx_device_set_report_rate);
	ADD(nyx_device_get_report_rate);
	ADD(nyx_device_set_property);
	ADD(nyx_device_get_property);
	ADD(nyx_device_info_get_info);
	ADD(nyx_device_info_query);
	ADD(nyx_firmware_update_query_current_version);
	ADD(nyx_firmware_update_get_available_versions_iterator);
	ADD(nyx_firmware_update_get_next_available_version);
	ADD(nyx_firmware_update_release_available_versions_iterator);
	ADD(nyx_firmware_update_flash);
	ADD(nyx_gps_init);
	ADD(nyx_gps_enable_mock);
	ADD(nyx_gps_set_mock_latency);
	ADD(nyx_gps_providers_query);
	ADD(nyx_gps_start);
	ADD(nyx_gps_stop);
	ADD(nyx_gps_cleanup);
	ADD(nyx_gps_inject_time);
	ADD(nyx_gps_inject_location);
	ADD(nyx_gps_delete_aiding_data);
	ADD(nyx_gps_set_position_mode);
	ADD(nyx_gps_inject_extra_cmd);
	ADD(nyx_gps_inject_xtra_data);
	ADD(nyx_gps_data_conn_open);
	ADD(nyx_gps_data_conn_closed);
	ADD(nyx_gps_data_conn_failed);
	ADD(nyx_gps_set_server);
	ADD(nyx_gps_send_ni_response);
	ADD(nyx_gps_set_ref_location);
	ADD(nyx_gps_set_set_id);
	ADD(nyx_gps_send_ni_message);
	ADD(nyx_gps_update_network_state);
	ADD(nyx_gps_update_network_availability);
	ADD(nyx_gps_add_geofence_area);
	ADD(nyx_gps_remove_geofence_area);
	ADD(nyx_gps_pause_geofence);
	ADD(nyx_gps_resume_geofence);
	ADD(nyx_gps_init_xtra_client);
	ADD(nyx_gps_stop_xtra_client);
	ADD(nyx_gps_download_xtra_data);
	ADD(nyx_gps_download_ntp_time);
	ADD(nyx_gps_get_debug_data);
	ADD(nyx_gps_set_nfw_callback);
	ADD(nyx_haptics_vibrate);
	ADD(nyx_haptics_cancel);
	ADD(nyx_haptics_cancel_all);
	ADD(nyx_led_controller_execute_effect);
	ADD(nyx_led_controller_stop);
	ADD(nyx_led_controller_get_state);
	ADD(nyx_led_controller_set_abl_state);
	ADD(nyx_led_controller_set_mode);
	ADD(nyx_led_set_brightness);
	ADD(nyx_led_get_brightness);
	ADD(nyx_mass_storage_mode_set_mode);
	ADD(nyx_mass_storage_mode_get_state);
	ADD(nyx_mass_storage_mode_register_change_callback);
	ADD(nyx_os_info_query);
	ADD(nyx_security2_create_aes_key);
	ADD(nyx_security2_crypt_aes);
	ADD(nyx_security2_crypt_aes_simple);
	ADD(nyx_security2_create_rsa_key);
	ADD(nyx_security2_crypt_rsa);
	ADD(nyx_security2_create_des3_key);
	ADD(nyx_security2_crypt_des3);
	ADD(nyx_security2_crypt_des3_simple);
	ADD(nyx_security2_create_hmac_key);
	ADD(nyx_security2_hmac);
	ADD(nyx_security_create_aes_key);
	ADD(nyx_security_crypt_aes);
	ADD(nyx_security_create_rsa_key);
	ADD(nyx_security_crypt_rsa);
	ADD(nyx_security_init_hash);
	ADD(nyx_security_update_hash);
	ADD(nyx_security_finalize_hash);
	ADD(nyx_security_finalize_and_save_hash);
	ADD(nyx_security_load_hash);
	ADD(nyx_security_save_certificate);
	ADD(nyx_security_load_certificate);
	ADD(nyx_sensor_bearing_get_location);
	ADD(nyx_sensor_bearing_set_location);
	ADD(nyx_sensor_orientation_get_threshold);
	ADD(nyx_sensor_orientation_set_threshold);
	ADD(nyx_system_set_alarm);
	ADD(nyx_system_query_next_alarm);
	ADD(nyx_system_query_rtc_time);
	ADD(nyx_system_suspend);
	ADD(nyx_system_suspend_async);
	ADD(nyx_system_resume);
	ADD(nyx_system_shutdown);
	ADD(nyx_system_cpu_boost_mode);
	ADD(nyx_system_cpu_normal_mode);
	ADD(nyx_system_reboot);
	ADD(nyx_system_erase_partition);
	ADD(nyx_touchpanel_set_active_scan_rate);
	ADD(nyx_touchpanel_get_active_scan_rate);
	ADD(nyx_touchpanel_set_idle_scan_rate);
	ADD(nyx_touchpanel_get_idle_scan_rate);
	ADD(nyx_touchpanel_set_mode);
	ADD(nyx_touchpanel_get_mode);
	return g_test_run();
}
