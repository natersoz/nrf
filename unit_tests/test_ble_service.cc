/**
 * @file test_ble_service.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "gtest/gtest.h"

#include "ble/service/gap_service.h"
#include "ble/gatt_characteristic.h"
#include "ble/gatt_attribute.h"

#include "ble/service/battery_service.h"
#include "ble/service/current_time_service.h"
#include "ble/service/device_information_service.h"
#include "ble/service/adc_sensor_service.h"

#include "ble/gatt_write_ostream.h"
#include "std_stream.h"
#include "null_stream.h"
#include "buffer_stream.h"

#include "ble/gatt_descriptors.h"

#include <cstring>
#include <string>

static io::nullout_stream os;   // Change to io::stdout_stream for debug output

TEST(BleService, GapService)
{
    constexpr char   const device_name[]       = "periph";
    constexpr size_t const device_name_length  = std::size(device_name) - 1u;

    ble::gap::connection_parameters const gap_connection_parameters(
        ble::gap::connection_interval_msec(100),
        ble::gap::connection_interval_msec(200),
        0u,
        ble::gap::supervision_timeout_msec(4000u));

    ble::service::device_name   device_name_characteristic(device_name, device_name_length);
    ble::service::appearance    appearance_characteristic(ble::gatt::appearance::unknown);
    ble::service::ppcp          ppcp_characteristic(gap_connection_parameters);
    ble::service::gap_service   gap_service;

    gap_service.characteristic_add(device_name_characteristic);
    gap_service.characteristic_add(appearance_characteristic);
    gap_service.characteristic_add(ppcp_characteristic);

    ASSERT_EQ(gap_service.characteristic_list.size(), 3u);

    for (auto const& node : gap_service.characteristic_list)
    {
        ble::gatt::characteristic const& characteristic =
            dynamic_cast<ble::gatt::characteristic const&>(node);

        ASSERT_EQ(characteristic.uuid.is_ble(), true);
        ASSERT_TRUE(
            (characteristic.uuid ==
             ble::att::uuid(ble::gatt::characteristic_type::device_name)) or
            (characteristic.uuid ==
             ble::att::uuid(ble::gatt::characteristic_type::appearance)) or
            (characteristic.uuid ==
             ble::att::uuid(ble::gatt::characteristic_type::ppcp)));
    }

    ble::gatt::service_write(os, gap_service);
    os.write("\n", 1u);
}

TEST(BleService, BatteryService)
{
    ble::service::battery_level         battery_level_characteristic;
    ble::service::battery_power_state   battery_power_characteristic;
    ble::service::battery_service       battery_service;

    battery_service.characteristic_add(battery_level_characteristic);
    battery_service.characteristic_add(battery_power_characteristic);

    ASSERT_EQ(battery_service.characteristic_list.size(), 2u);

    for (auto const& node : battery_service.characteristic_list)
    {
        ble::gatt::characteristic const& characteristic =
            dynamic_cast<ble::gatt::characteristic const&>(node);

        ASSERT_EQ(characteristic.uuid.is_ble(), true);
        ASSERT_TRUE(
            (characteristic.uuid ==
             ble::att::uuid(ble::gatt::characteristic_type::battery_level)) or
            (characteristic.uuid ==
             ble::att::uuid(ble::gatt::characteristic_type::battery_power_state)));
    }

    ble::gatt::service_write(os, battery_service);
    os.write("\n", 1u);
}

TEST(BleService, CurrentTimeService)
{
    ble::service::current_time_service current_time_service;

    for (auto const& node : current_time_service.characteristic_list)
    {
        ble::gatt::characteristic const& characteristic =
            dynamic_cast<ble::gatt::characteristic const&>(node);

        ASSERT_EQ(characteristic.uuid.is_ble(), true);
        ASSERT_TRUE((characteristic.uuid ==
                     ble::att::uuid(ble::gatt::characteristic_type::current_time)));
    }

    ble::gatt::service_write(os, current_time_service);
    os.write("\n", 1u);
}

TEST(BleService, CustomService)
{
    ble::att::uuid const uuid_service({
        0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
        0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    });

    ble::att::uuid const uuid_characteristic({
        0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
        0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    });

    ble::gatt::properties const props(ble::gatt::properties::read   |
                                      ble::gatt::properties::write  |
                                      ble::gatt::properties::notify |
                                      0u);

    ble::gatt::service custom_service(
        uuid_service, ble::gatt::attribute_type::primary_service);

    ble::gatt::characteristic custom_characteristic(
        uuid_characteristic,
        ble::gatt::properties::broadcast |
        ble::gatt::properties::read      |
        ble::gatt::properties::write     |
        ble::gatt::properties::notify
        );

    custom_service.characteristic_add(custom_characteristic);

    for (auto const& node : custom_service.characteristic_list)
    {
        ble::gatt::characteristic const& characteristic =
            dynamic_cast<ble::gatt::characteristic const&>(node);

        ASSERT_EQ(characteristic.uuid.is_ble(), false);
        ASSERT_EQ(characteristic.uuid, uuid_characteristic);
    }

    ble::gatt::service_write(os, custom_service);
    os.write("\n", 1u);
}

TEST(BleService, DeclarationToChars)
{
    using ble::gatt::properties;
    uint16_t const props = properties::read | properties::write |
                           properties::write_without_response |
                           properties::write_with_signature |
                           properties::write_reliable | properties::write_aux;
    ble::gatt::declaration const decl(ble::gatt::attribute_type::characteristic, props);

    // The longest conversion fits exactly, null terminated; ptr is the terminator.
    char buffer[ble::gatt::declaration::conversion_length];
    std::fill(std::begin(buffer), std::end(buffer), 'x');
    std::to_chars_result const result = decl.to_chars(std::begin(buffer), std::end(buffer));
    EXPECT_EQ(result.ec, std::errc{});
    EXPECT_EQ(result.ptr, std::end(buffer) - 1);
    EXPECT_EQ(*result.ptr, '\0');
    EXPECT_STREQ(buffer, "type: 0x2803 props: 0x03ce -rw--NSRA");

    // One byte short.
    std::to_chars_result const short_result =
        decl.to_chars(std::begin(buffer), std::end(buffer) - 1);
    EXPECT_EQ(short_result.ec, std::errc::value_too_large);
}

TEST(BleService, AttributeWriteDescriptors)
{
    ble::att::uuid const uuid_characteristic({
        0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
        0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    });

    ble::gatt::characteristic characteristic(
        uuid_characteristic,
        ble::gatt::properties::read | ble::gatt::properties::notify);

    constexpr char const user_string[] = "temp";
    ble::gatt::cccd cccd(characteristic);
    ble::gatt::cpfd cpfd(characteristic, ble::gatt::format::uint16, -2,
                         ble::gatt::units_type::degree_Celsius);
    ble::gatt::cud  cud(characteristic, user_string, std::size(user_string) - 1u);
    ble::gatt::sccd sccd(characteristic);

    cccd.configuration_bits = ble::gatt::cccd::notification_enable;

    characteristic.descriptor_add(cccd);
    characteristic.descriptor_add(cpfd);
    characteristic.descriptor_add(cud);
    characteristic.descriptor_add(sccd);

    io::buffer_stream bos;
    ble::gatt::attribute_write(bos, characteristic);
    os.write(bos.text.data(), bos.text.size());

    std::string const& text = bos.text;
    EXPECT_NE(text.find("\n    cccd: 0x0001 n- "), std::string::npos) << text;
    EXPECT_NE(text.find("\n    cpfd: fmt: 0x06 exp: -2 degree_Celsius "),
              std::string::npos) << text;
    EXPECT_NE(text.find("\n    cud: 'temp' "), std::string::npos) << text;
    EXPECT_NE(text.find("\n    descriptor: sccd "),
              std::string::npos) << text;
    EXPECT_EQ(text.find("\n\n"), std::string::npos) << text;

    // The declarations line up in one column after the label.
    std::size_t line_start = 0u;
    while (line_start < text.size())
    {
        std::size_t line_end = text.find('\n', line_start);
        if (line_end == std::string::npos) { line_end = text.size(); }
        std::string const line = text.substr(line_start, line_end - line_start);
        EXPECT_EQ(line.find(" type: 0x"), 52u) << line;
        line_start = line_end + 1u;
    }
}

TEST(BleService, CpfdValue)
{
    ble::att::uuid const uuid_characteristic({
        0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
        0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    });

    ble::gatt::characteristic characteristic(
        uuid_characteristic, ble::gatt::properties::read);

    ble::gatt::cpfd const cpfd(characteristic, ble::gatt::format::uint16, -2,
                               ble::gatt::units_type::degree_Celsius);

    uint8_t const expected[] = { 0x06, 0xFE, 0x2F, 0x27, 0x01, 0x00, 0x00 };
    ASSERT_EQ(cpfd.data_length(), std::size(expected));
    ASSERT_NE(cpfd.data_pointer(), nullptr);
    EXPECT_EQ(std::memcmp(cpfd.data_pointer(), expected, std::size(expected)), 0);
    EXPECT_EQ(cpfd.name_space, ble::gatt::cpfd::name_space_bluetooth_sig);
    EXPECT_TRUE(cpfd.is_typed());
}

TEST(BleService, AttributeWriteDiscoveredDescriptor)
{
    ble::att::uuid const uuid_characteristic({
        0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
        0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    });

    ble::gatt::characteristic characteristic(
        uuid_characteristic,
        ble::gatt::properties::read | ble::gatt::properties::notify);

    // As a GATT client creates a descriptor during discovery: a plain
    // descriptor_base whose attribute type is set afterwards.
    ble::gatt::descriptor_base discovered;
    discovered.decl.attribute_type = ble::gatt::attribute_type::cccd;
    discovered.decl.handle         = 0x0010u;
    discovered.characteristic_ptr  = &characteristic;
    characteristic.descriptor_add(discovered);

    EXPECT_FALSE(discovered.is_typed());

    io::buffer_stream bos;
    ble::gatt::attribute_write(bos, characteristic);
    os.write(bos.text.data(), bos.text.size());

    EXPECT_NE(bos.text.find("\n    descriptor: cccd "), std::string::npos) << bos.text;
    EXPECT_EQ(bos.text.find("cccd: 0x"), std::string::npos) << bos.text;
}

TEST(BleService, CurrentTimeValue)
{
    ble::service::current_time current_time;
    using adjust_reason = ble::service::current_time::adjust_reason;

    // An unset time is all zeroes: unknown.
    uint8_t const zero[10] = {};
    ASSERT_EQ(current_time.data_length(), 10u);
    EXPECT_EQ(std::memcmp(current_time.data_pointer(), zero, sizeof(zero)), 0);

    utility::gregorian const date(2026u, utility::gregorian::December, 12u, 15u, 38u, 59u);
    current_time.set(date, utility::gregorian::saturday, 128u, adjust_reason::manual);

    uint8_t const expected[] = {
        0xEA, 0x07,                 // 2026, little endian
        12u, 12u, 15u, 38u, 59u,    // month, day, hours, minutes, seconds
        6u,                         // saturday
        128u,                       // 1/2 second
        0x01,                       // manual adjustment
    };
    EXPECT_EQ(std::memcmp(current_time.data_pointer(), expected, sizeof(expected)), 0);

    utility::gregorian const decoded = current_time.date();
    EXPECT_EQ(decoded.year,         date.year);
    EXPECT_EQ(decoded.month,        date.month);
    EXPECT_EQ(decoded.day_of_month, date.day_of_month);
    EXPECT_EQ(decoded.hours,        date.hours);
    EXPECT_EQ(decoded.minutes,      date.minutes);
    EXPECT_EQ(decoded.seconds,      date.seconds);
    EXPECT_EQ(current_time.week_day(), utility::gregorian::saturday);
    EXPECT_EQ(current_time.fractions_256(), 128u);
    EXPECT_EQ(current_time.reason(), adjust_reason::manual);

    ble::service::date_time      date_time;
    ble::service::day_date_time  day_date_time;
    ble::service::exact_time_256 exact_time_256;
    EXPECT_EQ(date_time.data_length(),       7u);
    EXPECT_EQ(day_date_time.data_length(),   8u);
    EXPECT_EQ(exact_time_256.data_length(),  9u);
    EXPECT_EQ(date_time.uuid,      ble::att::uuid(ble::gatt::characteristic_type::date_time));
    EXPECT_EQ(day_date_time.uuid,  ble::att::uuid(ble::gatt::characteristic_type::day_date_time));
    EXPECT_EQ(exact_time_256.uuid, ble::att::uuid(ble::gatt::characteristic_type::exact_time_256));
}

TEST(BleService, SerialNumberFromBytes)
{
    uint8_t const bytes[] = { 0x42, 0xA9, 0x31, 0x22 };

    // Exactly fills the capacity.
    ble::service::serial_number_string<8u> full(bytes, sizeof(bytes));
    ASSERT_EQ(full.data_length(), 8u);
    EXPECT_EQ(std::memcmp(full.data_pointer(), "42A93122", 8u), 0);

    // Fewer bytes than the capacity: no NUL padding is sent.
    ble::service::serial_number_string<16u> shorter(bytes, sizeof(bytes));
    ASSERT_EQ(shorter.data_length(), 8u);
    EXPECT_EQ(std::memcmp(shorter.data_pointer(), "42A93122", 8u), 0);

    // More bytes than the capacity: the extra bytes are not used.
    ble::service::serial_number_string<4u> longer(bytes, sizeof(bytes));
    ASSERT_EQ(longer.data_length(), 4u);
    EXPECT_EQ(std::memcmp(longer.data_pointer(), "42A9", 4u), 0);

    ble::service::serial_number_string<4u> none(nullptr, 4u);
    EXPECT_EQ(none.data_length(), 0u);
}

TEST(BleService, SerialNumberFromString)
{
    ble::service::serial_number_string<16u> sn("SN-123");
    ASSERT_EQ(sn.data_length(), 6u);
    EXPECT_EQ(std::memcmp(sn.data_pointer(), "SN-123", 6u), 0);

    ble::service::serial_number_string<4u> cut("SN-123");
    ASSERT_EQ(cut.data_length(), 4u);
    EXPECT_EQ(std::memcmp(cut.data_pointer(), "SN-1", 4u), 0);

    ble::service::serial_number_string<4u> none(static_cast<char const*>(nullptr));
    EXPECT_EQ(none.data_length(), 0u);
}

TEST(BleService, CharacteristicFindAttribute)
{
    ble::gatt::characteristic characteristic(
        ble::gatt::characteristic_type::battery_level,
        ble::gatt::properties::read);
    ble::gatt::cccd cccd(characteristic);
    ble::gatt::cud  cud(characteristic, "level", 5u);
    characteristic.descriptor_add(cccd);
    characteristic.descriptor_add(cud);

    // Nothing assigned: handle 0 does not match the unassigned handles.
    EXPECT_EQ(characteristic.find_attribute(ble::att::handle_invalid), nullptr);

    characteristic.decl.handle   = 0x0010u;
    characteristic.value_handle  = 0x0011u;
    cccd.decl.handle             = 0x0012u;
    cud.decl.handle              = 0x0013u;

    EXPECT_EQ(characteristic.find_attribute(0x0011u), &characteristic);
    EXPECT_EQ(characteristic.find_attribute(0x0012u), &cccd);
    EXPECT_EQ(characteristic.find_attribute(0x0013u), &cud);
    EXPECT_EQ(characteristic.find_attribute(0x0014u), nullptr);
    EXPECT_EQ(characteristic.find_attribute(ble::att::handle_invalid), nullptr);

    characteristic.descriptor_list.clear();
}

TEST(BleService, CharacteristicHandleRange)
{
    ble::gatt::characteristic characteristic(
        ble::gatt::characteristic_type::battery_level,
        ble::gatt::properties::read);
    characteristic.decl.handle   = 0x0010u;
    characteristic.value_handle  = 0x0011u;

    // No descriptors: the declaration and the value.
    EXPECT_EQ(characteristic.handle_range(),
              ble::att::handle_range(0x0010u, 0x0011u));

    // Descriptors listed out of handle order, as on the server where the
    // SoftDevice numbers the CCCD first.
    ble::gatt::cud  cud(characteristic, "level", 5u);
    ble::gatt::cccd cccd(characteristic);
    characteristic.descriptor_add(cud);
    characteristic.descriptor_add(cccd);
    cud.decl.handle  = 0x0013u;
    cccd.decl.handle = 0x0012u;
    EXPECT_EQ(characteristic.handle_range(),
              ble::att::handle_range(0x0010u, 0x0013u));

    // An unassigned descriptor handle does not end the range at 0.
    cud.decl.handle = ble::att::handle_invalid;
    EXPECT_EQ(characteristic.handle_range(),
              ble::att::handle_range(0x0010u, 0x0012u));

    characteristic.descriptor_list.clear();
}

namespace
{
struct adc_acquisition_counter:
    public ble::service::custom::adc_sensor_acquisition<int16_t>
{
    void init() override {}
    void conversion_start() override { ++this->start_count; }
    void conversion_stop()  override { ++this->stop_count; }

    unsigned int start_count = 0u;
    unsigned int stop_count  = 0u;
};
} // anonymous namespace

TEST(BleService, AdcSamplesCccdStartsAndStops)
{
    ble::service::custom::adc_samples_characteristic<int16_t, 8u> samples;
    adc_acquisition_counter acquisition;
    samples.set_adc_sensor_acq(acquisition);

    auto cccd_write = [&samples](uint16_t bits) {
        samples.cccd.write(ble::att::op_code::write_request, 0u,
                           sizeof(bits), &bits);
    };

    EXPECT_EQ(samples.data_length(), 0u);
    EXPECT_EQ(samples.data_length_max(), 8u * sizeof(int16_t));

    cccd_write(ble::gatt::cccd::notification_enable);
    EXPECT_EQ(acquisition.start_count, 1u);
    cccd_write(ble::gatt::cccd::notification_enable |
               ble::gatt::cccd::indication_enable);     // Still enabled.
    EXPECT_EQ(acquisition.start_count, 1u);
    EXPECT_EQ(acquisition.stop_count,  0u);

    cccd_write(0u);
    EXPECT_EQ(acquisition.stop_count,  1u);
    cccd_write(0u);                                     // Still disabled.
    EXPECT_EQ(acquisition.stop_count,  1u);
    EXPECT_EQ(acquisition.start_count, 1u);

    samples.descriptor_list.clear();
}

TEST(BleService, AdcEnableValue)
{
    ble::service::custom::adc_enable_characteristic<8u> enable;
    EXPECT_EQ(enable.data_length(), 8u);
    EXPECT_FALSE(enable.channel_enabled(0u));

    // Any byte value from a client: non-zero is enabled.
    uint8_t const value[] = { 0x00, 0x01, 0x02, 0xFF };
    EXPECT_EQ(enable.write(ble::att::op_code::write_request, 0u,
                           sizeof(value), value), sizeof(value));
    EXPECT_FALSE(enable.channel_enabled(0u));
    EXPECT_TRUE (enable.channel_enabled(1u));
    EXPECT_TRUE (enable.channel_enabled(2u));
    EXPECT_TRUE (enable.channel_enabled(3u));
    EXPECT_FALSE(enable.channel_enabled(4u));
    EXPECT_FALSE(enable.channel_enabled(8u));           // Out of range.
}
