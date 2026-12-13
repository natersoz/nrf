/**
 * @file test_uuid.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "gtest/gtest.h"
#include "ble/uuid.h"
#include "ble/service/custom_uuid.h"
#include <boost/uuid/string_generator.hpp>
#include <boost/uuid/uuid_io.hpp>

#include <cstdint>
#include <iostream>
#include <iterator>
#include <sstream>
#include <iomanip>

static constexpr bool debug_print = false;

inline std::ostream &operator<<(std::ostream &os, int8_t value)
{
    return os << static_cast<int>(value);
}

inline std::ostream &operator<<(std::ostream &os, uint8_t value)
{
    return os << static_cast<unsigned int>(value);
}

TEST(UUID, BLE_compare)
{
    ble::att::uuid const uuid_test_ble_1 = 0x2800u;
    ble::att::uuid const uuid_test_ble_2 = 0x2801u;

    char uuid_char_buffer_1[ble::att::uuid::conversion_length];
    char uuid_char_buffer_2[ble::att::uuid::conversion_length];
    uuid_test_ble_1.to_chars(uuid_char_buffer_1, uuid_char_buffer_1 + ble::att::uuid::conversion_length);
    uuid_test_ble_2.to_chars(uuid_char_buffer_2, uuid_char_buffer_2 + ble::att::uuid::conversion_length);

    std::ostringstream str_stream_1;
    std::ostringstream str_stream_2;

    str_stream_1 << uuid_test_ble_1;
    str_stream_2 << uuid_test_ble_2;

    ASSERT_EQ(str_stream_1.str(), uuid_char_buffer_1);
    ASSERT_EQ(str_stream_2.str(), uuid_char_buffer_2);

    if (debug_print)
    {
        std::cout << "0x2800: " << uuid_test_ble_1 << std::endl;
        std::cout << "0x2801: " << uuid_test_ble_2 << std::endl;

        std::cout << "0x2800: to_chars(): " << uuid_char_buffer_1 << std::endl;
        std::cout << "0x2801: to_chars(): " << uuid_char_buffer_2 << std::endl;
    }

    ASSERT_EQ(uuid_test_ble_1.end() - uuid_test_ble_1.begin(),16u);
    ASSERT_TRUE(uuid_test_ble_1.is_ble());
    ASSERT_TRUE(uuid_test_ble_2.is_ble());

    ASSERT_TRUE( uuid_test_ble_2  > uuid_test_ble_1);
    ASSERT_TRUE( uuid_test_ble_2 >= uuid_test_ble_1);
    ASSERT_FALSE(uuid_test_ble_2 <  uuid_test_ble_1);
    ASSERT_FALSE(uuid_test_ble_2 <= uuid_test_ble_1);
    ASSERT_FALSE(uuid_test_ble_2 == uuid_test_ble_1);
    ASSERT_TRUE( uuid_test_ble_2 != uuid_test_ble_1);
}

TEST(UUID, UUID_reverse)
{
    ble::att::uuid const uuid_test = {{{
        0x12, 0x34, 0x56, 0x78,
        0x9a, 0xbc,
        0xde, 0xf0,
        0xa1, 0xb2,
        0xc3, 0xd4, 0xca, 0xfe, 0xba, 0xbe
    }}};

    ble::att::uuid const uuid_test_rev = uuid_test.reverse();
    ASSERT_EQ(uuid_test_rev.reverse(), uuid_test);
}

TEST(UUID, BLE_get_u16_u32)
{
    ble::att::uuid const uuid_16(0x2902u);
    EXPECT_EQ(uuid_16.get_u16(), 0x2902u);
    EXPECT_EQ(uuid_16.get_u32(), 0x00002902u);

    // The upper 16 bits of a 32-bit BLE UUID must be preserved.
    ble::att::uuid const uuid_32(0x12345678u);
    EXPECT_TRUE(uuid_32.is_ble());
    EXPECT_EQ(uuid_32.get_u32(), 0x12345678u);
    EXPECT_EQ(uuid_32.get_u16(), 0x5678u);

    ble::att::uuid const uuid_max(0xffffffffu);
    EXPECT_EQ(uuid_max.get_u32(), 0xffffffffu);
}

/**
 * The expected strings are written out in full rather than derived from
 * uuid::base so that they check its value.
 * @see BLUETOOTH SPECIFICATION Version 5.0 | Vol 3, Part B, 2.5.1 UUID
 */
TEST(UUID, BLE_base)
{
    boost::uuids::string_generator generate;

    EXPECT_EQ(boost::uuids::to_string(ble::att::uuid::base),
              "00000000-0000-1000-8000-00805f9b34fb");

    char buffer[ble::att::uuid::conversion_length];
    ble::att::uuid const uuid_16(0x1800u);
    uuid_16.to_chars(std::begin(buffer), std::end(buffer));
    EXPECT_STREQ(buffer, "00001800-0000-1000-8000-00805f9b34fb");

    // Each of the constructors expands a short UUID with the base.
    boost::uuids::uuid const cccd =
        generate("00002902-0000-1000-8000-00805f9b34fb");
    EXPECT_EQ(ble::att::uuid(0x2902u),                             ble::att::uuid(cccd));
    EXPECT_EQ(ble::att::uuid(ble::gatt::descriptor_type::cccd),    ble::att::uuid(cccd));
    EXPECT_EQ(ble::att::uuid(ble::gatt::attribute_type::cccd),     ble::att::uuid(cccd));
    EXPECT_EQ(ble::att::uuid(ble::gatt::service_type::generic_access),
              ble::att::uuid(generate("00001800-0000-1000-8000-00805f9b34fb")));
    EXPECT_EQ(ble::att::uuid(ble::gatt::characteristic_type::device_name),
              ble::att::uuid(generate("00002a00-0000-1000-8000-00805f9b34fb")));

    // A SIG UUID received in its full 128-bit form is a BLE assigned value.
    EXPECT_TRUE(ble::att::uuid(cccd).is_ble());
    EXPECT_EQ(ble::att::uuid(cccd).get_u16(), 0x2902u);

    // Vendor specific UUIDs are not, even if they differ by one byte.
    EXPECT_FALSE(ble::att::uuid(
        generate("00002902-0000-1000-8000-00805f9b34fc")).is_ble());
    EXPECT_FALSE(ble::att::uuid().is_ble());
}

TEST(UUID, ToCharsResult)
{
    ble::att::uuid const uuid_16(0x2a19u);

    char buffer[ble::att::uuid::conversion_length];
    std::to_chars_result const result = uuid_16.to_chars(std::begin(buffer), std::end(buffer));
    EXPECT_EQ(result.ec, std::errc{});
    EXPECT_EQ(result.ptr, std::end(buffer) - 1);
    EXPECT_EQ(*result.ptr, '\0');
    EXPECT_STREQ(buffer, "00002a19-0000-1000-8000-00805f9b34fb");

    std::to_chars_result const short_result =
        uuid_16.to_chars(std::begin(buffer), std::end(buffer) - 1);
    EXPECT_EQ(short_result.ec, std::errc::value_too_large);
    EXPECT_EQ(short_result.ptr, std::begin(buffer));
}

/// The central and the peripheral must build identical custom UUIDs.
TEST(UUID, CustomLayout)
{
    using namespace ble::service::custom;
    boost::uuids::string_generator gen;

    EXPECT_EQ(uuid_service(services::adc_sensor),
              ble::att::uuid(gen("00000000-0001-494c-86c6-052628e7d83f")));
    EXPECT_EQ(uuid_characteristic(services::adc_sensor, characteristics::adc_samples),
              ble::att::uuid(gen("00000001-0001-494c-86c6-052628e7d83f")));
    EXPECT_EQ(uuid_characteristic(services::adc_sensor, characteristics::adc_enable),
              ble::att::uuid(gen("00000002-0001-494c-86c6-052628e7d83f")));

    ble::att::uuid const samples =
        uuid_characteristic(services::adc_sensor, characteristics::adc_samples);
    EXPECT_FALSE(samples.is_ble());
}
