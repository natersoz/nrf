###
# File: nrf/unit_tests/CMakeLists.txt
# @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
#
# Nordic SDK unit tests
#
# Typical usage:
# cmake -S . -B ./_build
# cmake --build ./_build
#
# Optional build parameters:
# --parallel <N> --target <target_name> --verbose
###

cmake_minimum_required(VERSION 4.0.0)

project(unit_tests LANGUAGES C CXX)

# Write compile_commands.json in the build directory for clangd;
# the .clangd file in this directory points clangd at it.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT DEFINED PROJECT_ROOT)
    set(PROJECT_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
endif()

if(NOT DEFINED BOOST_ROOT)
    set(BOOST_ROOT ${PROJECT_ROOT}/external/boost)
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED YES)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED YES)

option(ENABLE_TESTING "Enable building tests" ON)

if(NOT ENABLE_TESTING)
    return()
endif()

# ---- GoogleTest (download at configure time) ----
include(FetchContent)

FetchContent_Declare(
    googletest
    URL      https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
    URL_HASH SHA256=40d4ec942217dcc84a9ebe2a68584ada7d4a33a8ee958755763278ea1c5e18ff
)

FetchContent_MakeAvailable(googletest)

enable_testing()
include(GoogleTest)

set(TEST_INCLUDE_DIRS
    ${PROJECT_ROOT}
    ${PROJECT_ROOT}/utility
    ${PROJECT_ROOT}/logger
    ${PROJECT_ROOT}/nordic/peripherals
)

# Warnings for the project's code and the tests; GoogleTest builds with its own.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    set(TEST_WARNINGS -Wall -Wextra -Wpedantic -Werror)
elseif(MSVC)
    set(TEST_WARNINGS /W4 /WX)
endif()

# The formatting and logging sources most tests link, built once:
# the logger with its host stubs for ASSERT() and the RTC.
add_library(test_logger_support STATIC
    ${PROJECT_ROOT}/utility/int_to_string.cc
    ${PROJECT_ROOT}/utility/vwritef.cc
    ${PROJECT_ROOT}/utility/format_conversion.cc
    ${PROJECT_ROOT}/utility/write_data.cc
    ${PROJECT_ROOT}/logger/logger.cc
    assert_stubs.cc
    rtc_stubs.cc
)
target_include_directories(test_logger_support PRIVATE ${TEST_INCLUDE_DIRS})
target_compile_options(test_logger_support PRIVATE ${TEST_WARNINGS})

function(add_gtest name)
    add_executable(${name} ${ARGN})

    target_include_directories(${name}
        PRIVATE
            ${TEST_INCLUDE_DIRS}

        PRIVATE SYSTEM
            ${BOOST_ROOT}
    )

    target_compile_options(${name} PRIVATE ${TEST_WARNINGS})

    target_link_libraries(${name}
        PRIVATE
            GTest::gtest
            GTest::gtest_main
    )

    gtest_discover_tests(${name})
endfunction()


add_gtest(test_bit_manip
    test_bit_manip.cc
)

add_gtest(test_gap_address_table
    test_gap_address_table.cc
    ${PROJECT_ROOT}/utility/int_to_string.cc
)

add_gtest(test_ltv_encode
    test_ltv_encode.cc
    ${PROJECT_ROOT}/ble/ltv_encode.cc
)

add_gtest(test_hci_error_codes
    test_hci_error_codes.cc
    ${PROJECT_ROOT}/ble/hci_error_codes.cc
)

add_gtest(test_gap_advertising
    test_gap_advertising.cc
)

add_gtest(test_gap_connection_parameters
    test_gap_connection_parameters.cc
)

add_gtest(test_gap_scan_parameters
    test_gap_scan_parameters.cc
)

add_gtest(test_ble_service_container
    test_ble_service_container.cc
    ${PROJECT_ROOT}/ble/gatt_attribute.cc
    ${PROJECT_ROOT}/ble/gatt_declaration.cc
    ${PROJECT_ROOT}/ble/gatt_service.cc
    ${PROJECT_ROOT}/ble/gatt_service_container.cc
    ${PROJECT_ROOT}/ble/gatt_service_discovery_iterator.cc
    ${PROJECT_ROOT}/ble/gatt_write_ostream.cc
    ${PROJECT_ROOT}/ble/uuid.cc
    ${PROJECT_ROOT}/ble/gatt_enum_types_strings.cc
)
target_link_libraries(test_ble_service_container PRIVATE test_logger_support)

add_gtest(test_gap_connection
    test_gap_connection.cc
    ${PROJECT_ROOT}/ble/gap_connection.cc
    ${PROJECT_ROOT}/ble/gap_connection_negotiation_state.cc
    ${PROJECT_ROOT}/ble/gatt_attribute.cc
    ${PROJECT_ROOT}/ble/gatt_declaration.cc
    ${PROJECT_ROOT}/ble/gatt_service.cc
    ${PROJECT_ROOT}/ble/gatt_service_container.cc
    ${PROJECT_ROOT}/ble/gatt_service_discovery_iterator.cc
    ${PROJECT_ROOT}/ble/uuid.cc
    ${PROJECT_ROOT}/ble/gatt_enum_types_strings.cc
)
target_link_libraries(test_gap_connection PRIVATE test_logger_support)

add_gtest(test_gatts_event_observer
    test_gatts_event_observer.cc
    ${PROJECT_ROOT}/ble/gap_connection.cc
    ${PROJECT_ROOT}/ble/gap_connection_negotiation_state.cc
    ${PROJECT_ROOT}/ble/gatts_event_observer.cc
    ${PROJECT_ROOT}/ble/gattc_event_observer.cc
    ${PROJECT_ROOT}/ble/gatts_value_notify.cc
    ${PROJECT_ROOT}/ble/service/battery_service.cc
    ${PROJECT_ROOT}/ble/gattc_service_builder.cc
    ${PROJECT_ROOT}/ble/gatt_attribute.cc
    ${PROJECT_ROOT}/ble/gatt_declaration.cc
    ${PROJECT_ROOT}/ble/gatt_service.cc
    ${PROJECT_ROOT}/ble/gatt_service_container.cc
    ${PROJECT_ROOT}/ble/gatt_service_discovery_iterator.cc
    ${PROJECT_ROOT}/ble/uuid.cc
    ${PROJECT_ROOT}/ble/gatt_enum_types_strings.cc
)
target_link_libraries(test_gatts_event_observer PRIVATE test_logger_support)

add_gtest(test_gattc_service_builder
    test_gattc_service_builder.cc
    ${PROJECT_ROOT}/ble/gattc_service_builder.cc
    ${PROJECT_ROOT}/ble/gatt_attribute.cc
    ${PROJECT_ROOT}/ble/gatt_declaration.cc
    ${PROJECT_ROOT}/ble/gatt_service.cc
    ${PROJECT_ROOT}/ble/gatt_service_container.cc
    ${PROJECT_ROOT}/ble/gatt_service_discovery_iterator.cc
    ${PROJECT_ROOT}/ble/uuid.cc
    ${PROJECT_ROOT}/ble/gatt_enum_types_strings.cc
)
target_link_libraries(test_gattc_service_builder PRIVATE test_logger_support)

add_gtest(test_ble_service
    test_ble_service.cc

    ${PROJECT_ROOT}/ble/service/custom_uuid.cc
    ${PROJECT_ROOT}/ble/gatt_attribute.cc
    ${PROJECT_ROOT}/ble/gatt_declaration.cc
    ${PROJECT_ROOT}/ble/gatt_service.cc
    ${PROJECT_ROOT}/ble/gatt_service_container.cc
    ${PROJECT_ROOT}/ble/gatt_service_discovery_iterator.cc
    ${PROJECT_ROOT}/ble/gatt_write_ostream.cc
    ${PROJECT_ROOT}/ble/uuid.cc
    ${PROJECT_ROOT}/ble/gatt_enum_types_strings.cc
)
target_link_libraries(test_ble_service PRIVATE test_logger_support)

add_gtest(test_intrusive_list_notify
    test_intrusive_list_notify.cc
)

add_gtest(test_fixed_allocator
    test_fixed_allocator.cc
)

add_gtest(test_format_conversion
    test_format_conversion.cc
    ${PROJECT_ROOT}/utility/format_conversion.cc
)

add_gtest(test_float_to_string
    test_float_to_string.cc
    ${PROJECT_ROOT}/utility/int_to_string.cc
)

add_gtest(test_gregorian
    test_gregorian.cc
    ${PROJECT_ROOT}/utility/gregorian.cc
)
target_link_libraries(test_gregorian PRIVATE test_logger_support)

add_gtest(test_int_to_string
    test_int_to_string.cc
    ${PROJECT_ROOT}/utility/int_to_string.cc
)

add_gtest(test_logger
    test_logger.cc
)
target_link_libraries(test_logger PRIVATE test_logger_support)

add_gtest(test_make_array
    test_make_array.cc
)

add_gtest(test_observer
    test_observer.cc

    # ble::profile::connectable and its aggregates.
    ${PROJECT_ROOT}/ble/gap_connection.cc
    ${PROJECT_ROOT}/ble/gap_connection_negotiation_state.cc
    ${PROJECT_ROOT}/ble/gatts_event_observer.cc

    ${PROJECT_ROOT}/ble/gatt_attribute.cc
    ${PROJECT_ROOT}/ble/gatt_declaration.cc
    ${PROJECT_ROOT}/ble/gatt_service.cc
    ${PROJECT_ROOT}/ble/gatt_service_container.cc
    ${PROJECT_ROOT}/ble/gatt_service_discovery_iterator.cc
    ${PROJECT_ROOT}/ble/gatt_write_ostream.cc
    ${PROJECT_ROOT}/ble/uuid.cc
    ${PROJECT_ROOT}/ble/gatt_enum_types_strings.cc
)
target_link_libraries(test_observer PRIVATE test_logger_support)

add_gtest(test_text_conversions
    test_text_conversions.cc
    ${PROJECT_ROOT}/utility/gregorian.cc
)
target_link_libraries(test_text_conversions PRIVATE test_logger_support)

add_gtest(test_uuid
    test_uuid.cc
    ${PROJECT_ROOT}/ble/uuid.cc
    ${PROJECT_ROOT}/ble/service/custom_uuid.cc
    ${PROJECT_ROOT}/utility/int_to_string.cc
)
