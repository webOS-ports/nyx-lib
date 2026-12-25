# Copyright (c) 2026 Herman van Hazendonk <github.com@herrie.org>
# SPDX-License-Identifier: Apache-2.0

# On the build host: see run-host-tests.sh.

if(WEBOS_CONFIG_BUILD_TESTS)
	# test_device looks for its modules in the build tree, so the library is
	# built once more, with those paths.
	set(FAKE_MODULE_DIR ${CMAKE_CURRENT_BINARY_DIR}/modules)
	remove_definitions(-DNYX_MODULE_DIR=\"${NYX_MODULE_DIR}\")
	remove_definitions(-DNYX_MODULE_MOCK_DIR=\"${NYX_MODULE_MOCK_DIR}\")
	add_definitions(-DNYX_MODULE_DIR=\"${FAKE_MODULE_DIR}\")
	add_definitions(-DNYX_MODULE_MOCK_DIR=\"${FAKE_MODULE_DIR}.mock\")

	file(GLOB NYX_TESTED_SOURCE ../src/core/*.c ../src/device/*.c ../src/utils/*.c)
	add_library(nyx_tested SHARED ${NYX_TESTED_SOURCE})
	target_link_libraries(nyx_tested ${GLIB2_LDFLAGS} ${PMLOG_LDFLAGS} dl pthread rt)

	function(add_fake_module directory id)
		add_library(fake_${id} MODULE fake_module.c)
		target_link_libraries(fake_${id} nyx_tested ${GLIB2_LDFLAGS} ${PMLOG_LDFLAGS})
		set_target_properties(fake_${id} PROPERTIES PREFIX "" SUFFIX ".module"
				OUTPUT_NAME nyxLed${id} LIBRARY_OUTPUT_DIRECTORY ${directory}
				COMPILE_FLAGS "${ARGN}")
	endfunction()

	add_fake_module(${FAKE_MODULE_DIR} Main)
	add_fake_module(${FAKE_MODULE_DIR} NoOpen -DFAKE_NO_OPEN)
	add_fake_module(${FAKE_MODULE_DIR} NoClose -DFAKE_NO_CLOSE)
	add_fake_module(${FAKE_MODULE_DIR} NoMajor -DFAKE_NO_MAJOR)
	add_fake_module(${FAKE_MODULE_DIR} NoMinor -DFAKE_NO_MINOR)
	add_fake_module(${FAKE_MODULE_DIR} NoName -DFAKE_NO_NAME)
	add_fake_module(${FAKE_MODULE_DIR} NoType -DFAKE_NO_TYPE)
	add_fake_module(${FAKE_MODULE_DIR} OtherMajor -DFAKE_OTHER_MAJOR)
	add_fake_module(${FAKE_MODULE_DIR}.mock Mock)
endif()

webos_add_test(test_device SOURCES test_device.c
		LIBRARIES nyx_tested ${GLIB2_LDFLAGS} ${PMLOG_LDFLAGS} -ldl)
webos_add_test(test_wrappers SOURCES test_wrappers.c
		LIBRARIES nyx_tested ${GLIB2_LDFLAGS} ${PMLOG_LDFLAGS})
webos_add_test(test_values SOURCES test_values.c
		LIBRARIES nyx_tested ${GLIB2_LDFLAGS} ${PMLOG_LDFLAGS} -lpthread)
