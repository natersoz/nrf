/**
 * @file ble/service/current_time_service.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * The Current Time Service and the time characteristics.
 * Each characteristic holds its value in the over the air format, little
 * endian with no padding, since the BLE stack reads and writes it directly.
 *
 * @see https://www.bluetooth.com/specifications/gatt
 */

#pragma once

#include "ble/gatt_service.h"
#include "ble/gatt_descriptors.h"
#include "ble/gatt_enum_types.h"

#include "gregorian.h"

#include <cstddef>
#include <cstdint>

namespace ble
{
namespace service
{
namespace time_value
{

/// The Date Time value length: year (2), month, day, hours, minutes, seconds.
static constexpr std::size_t const date_time_length = 7u;

/// Encode a gregorian date/time as a Date Time value.
inline void date_time_encode(uint8_t* value, utility::gregorian const& date)
{
    value[0] = static_cast<uint8_t>(date.year);
    value[1] = static_cast<uint8_t>(date.year >> 8u);
    value[2] = date.month;
    value[3] = date.day_of_month;
    value[4] = date.hours;
    value[5] = date.minutes;
    value[6] = date.seconds;
}

/// Decode a Date Time value as a gregorian date/time.
inline utility::gregorian date_time_decode(uint8_t const* value)
{
    uint16_t const year = static_cast<uint16_t>(value[0] | (value[1] << 8u));
    return utility::gregorian(year, value[2], value[3],
                              value[4], value[5], value[6]);
}

} // namespace time_value

/**
 * @struct date_time
 * The Date Time characteristic, 0x2A08.
 * @see https://www.bluetooth.com/specifications/gatt/viewer?attributeXmlFile=org.bluetooth.characteristic.date_time.xml
 */
struct date_time: public gatt::characteristic
{
    static constexpr std::size_t const value_length = time_value::date_time_length;

    virtual ~date_time() override             = default;

    date_time(date_time const&)               = delete;
    date_time(date_time &&)                   = delete;
    date_time& operator=(date_time const&)    = delete;
    date_time& operator=(date_time&&)         = delete;

    date_time() :
        gatt::characteristic(gatt::characteristic_type::date_time,
                             gatt::properties::read  |
                             gatt::properties::notify),
        cccd(*this),
        value{}
    {
        this->descriptor_add(this->cccd);
    }

    void set(utility::gregorian const& date) {
        time_value::date_time_encode(this->value, date);
    }

    utility::gregorian date() const {
        return time_value::date_time_decode(this->value);
    }

    virtual void const* data_pointer() const override { return this->value; }

    virtual att::length_t data_length() const override { return value_length; }

    gatt::client_characteristic_configuration_descriptor cccd;

private:
    uint8_t value[value_length];
};

/**
 * @struct day_date_time
 * The Day Date Time characteristic, 0x2A0A: Date Time and the day of week.
 * @see https://www.bluetooth.com/specifications/gatt/viewer?attributeXmlFile=org.bluetooth.characteristic.day_date_time.xml
 */
struct day_date_time: public gatt::characteristic
{
    static constexpr std::size_t const value_length = time_value::date_time_length + 1u;

    virtual ~day_date_time() override               = default;

    day_date_time(day_date_time const&)             = delete;
    day_date_time(day_date_time &&)                 = delete;
    day_date_time& operator=(day_date_time const&)  = delete;
    day_date_time& operator=(day_date_time&&)       = delete;

    day_date_time() :
        gatt::characteristic(gatt::characteristic_type::day_date_time,
                             gatt::properties::read  |
                             gatt::properties::notify),
        cccd(*this),
        value{}
    {
        this->descriptor_add(this->cccd);
    }

    void set(utility::gregorian const&       date,
             utility::gregorian::day_of_week week_day)
    {
        time_value::date_time_encode(this->value, date);
        this->value[7] = week_day;
    }

    utility::gregorian date() const {
        return time_value::date_time_decode(this->value);
    }

    utility::gregorian::day_of_week week_day() const {
        return static_cast<utility::gregorian::day_of_week>(this->value[7]);
    }

    virtual void const* data_pointer() const override { return this->value; }

    virtual att::length_t data_length() const override { return value_length; }

    gatt::client_characteristic_configuration_descriptor cccd;

private:
    uint8_t value[value_length];
};

/**
 * @struct exact_time_256
 * The Exact Time 256 characteristic, 0x2A0C: Day Date Time and the
 * fractions of a second in 1/256 second units.
 * @see https://www.bluetooth.com/specifications/gatt/viewer?attributeXmlFile=org.bluetooth.characteristic.exact_time_256.xml
 */
struct exact_time_256: public gatt::characteristic
{
    static constexpr std::size_t const value_length = time_value::date_time_length + 2u;

    virtual ~exact_time_256() override                = default;

    exact_time_256(exact_time_256 const&)             = delete;
    exact_time_256(exact_time_256 &&)                 = delete;
    exact_time_256& operator=(exact_time_256 const&)  = delete;
    exact_time_256& operator=(exact_time_256&&)       = delete;

    exact_time_256() :
        gatt::characteristic(gatt::characteristic_type::exact_time_256,
                             gatt::properties::read  |
                             gatt::properties::notify),
        cccd(*this),
        value{}
    {
        this->descriptor_add(this->cccd);
    }

    void set(utility::gregorian const&       date,
             utility::gregorian::day_of_week week_day,
             uint8_t                         fractions_256)
    {
        time_value::date_time_encode(this->value, date);
        this->value[7] = week_day;
        this->value[8] = fractions_256;
    }

    utility::gregorian date() const {
        return time_value::date_time_decode(this->value);
    }

    utility::gregorian::day_of_week week_day() const {
        return static_cast<utility::gregorian::day_of_week>(this->value[7]);
    }

    uint8_t fractions_256() const { return this->value[8]; }

    virtual void const* data_pointer() const override { return this->value; }

    virtual att::length_t data_length() const override { return value_length; }

    gatt::client_characteristic_configuration_descriptor cccd;

private:
    uint8_t value[value_length];
};

/**
 * @struct current_time
 * The Current Time characteristic, 0x2A2B: Exact Time 256 and the reason
 * the time was last adjusted.
 * @see https://www.bluetooth.com/specifications/gatt/viewer?attributeXmlFile=org.bluetooth.characteristic.current_time.xml
 */
struct current_time: public gatt::characteristic
{
    static constexpr std::size_t const value_length = time_value::date_time_length + 3u;

    /// A bit mask of the reasons the time was adjusted.
    enum class adjust_reason: uint8_t
    {
        none        = 0u,
        manual      = (1u << 0u),
        external    = (1u << 1u),
        time_zone   = (1u << 2u),
        dst         = (1u << 3u),
    };

    virtual ~current_time() override               = default;

    current_time(current_time const&)             = delete;
    current_time(current_time &&)                 = delete;
    current_time& operator=(current_time const&)  = delete;
    current_time& operator=(current_time&&)       = delete;

    /**
     * Read and notify are mandatory; write is optional, and lets a client
     * set the time.
     */
    current_time() :
        gatt::characteristic(gatt::characteristic_type::current_time,
                             gatt::properties::read  |
                             gatt::properties::write |
                             gatt::properties::notify),
        cccd(*this),
        value{}
    {
        this->descriptor_add(this->cccd);
    }

    void set(utility::gregorian const&       date,
             utility::gregorian::day_of_week week_day,
             uint8_t                         fractions_256,
             adjust_reason                   reason)
    {
        time_value::date_time_encode(this->value, date);
        this->value[7] = week_day;
        this->value[8] = fractions_256;
        this->value[9] = static_cast<uint8_t>(reason);
    }

    utility::gregorian date() const {
        return time_value::date_time_decode(this->value);
    }

    utility::gregorian::day_of_week week_day() const {
        return static_cast<utility::gregorian::day_of_week>(this->value[7]);
    }

    uint8_t fractions_256() const { return this->value[8]; }

    adjust_reason reason() const {
        return static_cast<adjust_reason>(this->value[9]);
    }

    virtual void const* data_pointer() const override { return this->value; }

    virtual att::length_t data_length() const override { return value_length; }

    gatt::client_characteristic_configuration_descriptor cccd;

private:
    uint8_t value[value_length];
};

/**
 * @struct time_zone
 * The Time Zone characteristic, 0x2A0E: the offset from UTC in 15 minute
 * units, [-48, 56]; -128 is unknown.
 * @see https://www.bluetooth.com/specifications/gatt/viewer?attributeXmlFile=org.bluetooth.characteristic.time_zone.xml
 */
struct time_zone: public gatt::characteristic
{
    virtual ~time_zone() override             = default;

    time_zone(time_zone const&)               = delete;
    time_zone(time_zone &&)                   = delete;
    time_zone& operator=(time_zone const&)    = delete;
    time_zone& operator=(time_zone&&)         = delete;

    time_zone() :
        gatt::characteristic(gatt::characteristic_type::time_zone,
                             gatt::properties::read),
        tz_offset(0)
    {
    }

    virtual void const* data_pointer() const override {
        return &this->tz_offset;
    }

    virtual att::length_t data_length() const override {
        return sizeof(this->tz_offset);
    }

    int8_t tz_offset;
};

/**
 * @struct dst_offset
 * The DST Offset characteristic, 0x2A0D.
 * @see https://www.bluetooth.com/specifications/gatt/viewer?attributeXmlFile=org.bluetooth.characteristic.dst_offset.xml
 */
struct dst_offset: public gatt::characteristic
{
    enum class offset: uint8_t
    {
        standard_time           = 0,
        daylight_time_half      = 2,
        daylight_time           = 4,
        daylight_time_double    = 8,
    };

    virtual ~dst_offset() override              = default;

    dst_offset(dst_offset const&)               = delete;
    dst_offset(dst_offset &&)                   = delete;
    dst_offset& operator=(dst_offset const&)    = delete;
    dst_offset& operator=(dst_offset&&)         = delete;

    dst_offset(offset dst_offset_value = offset::standard_time) :
        gatt::characteristic(gatt::characteristic_type::dst_offset,
                             gatt::properties::read),
        dst(dst_offset_value)
    {
    }

    virtual void const* data_pointer() const override { return &this->dst; }

    virtual att::length_t data_length() const override {
        return sizeof(this->dst);
    }

    offset dst;
};

/**
 * @struct time_source
 * The Time Source characteristic, 0x2A13.
 * @see https://www.bluetooth.com/specifications/gatt/viewer?attributeXmlFile=org.bluetooth.characteristic.time_source.xml
 */
struct time_source: public gatt::characteristic
{
    enum class source: uint8_t
    {
        unknown     = 0u,
        ntp         = 1u,
        gps         = 2u,
        radio       = 3u,
        manual      = 4u,
        atomic      = 5u,
        cell        = 6u,
    };

    virtual ~time_source() override               = default;

    time_source(time_source const&)               = delete;
    time_source(time_source &&)                   = delete;
    time_source& operator=(time_source const&)    = delete;
    time_source& operator=(time_source&&)         = delete;

    time_source() :
        gatt::characteristic(gatt::characteristic_type::time_source,
                             gatt::properties::read),
        time_source_value(source::unknown)
    {
    }

    virtual void const* data_pointer() const override {
        return &this->time_source_value;
    }

    virtual att::length_t data_length() const override {
        return sizeof(this->time_source_value);
    }

    source time_source_value;
};

/**
 * @struct time_accuracy
 * The Time Accuracy characteristic, 0x2A12: the drift since the last update
 * in 1/8 second units.
 * @see https://www.bluetooth.com/specifications/gatt/viewer?attributeXmlFile=org.bluetooth.characteristic.time_accuracy.xml
 */
struct time_accuracy: public gatt::characteristic
{
    static constexpr uint8_t const out_of_range = 254u;
    static constexpr uint8_t const unknown      = 255u;

    virtual ~time_accuracy() override                 = default;

    time_accuracy(time_accuracy const&)               = delete;
    time_accuracy(time_accuracy &&)                   = delete;
    time_accuracy& operator=(time_accuracy const&)    = delete;
    time_accuracy& operator=(time_accuracy&&)         = delete;

    time_accuracy() :
        gatt::characteristic(gatt::characteristic_type::time_accuracy,
                             gatt::properties::read),
        accuracy(unknown)
    {
    }

    virtual void const* data_pointer() const override {
        return &this->accuracy;
    }

    virtual att::length_t data_length() const override {
        return sizeof(this->accuracy);
    }

    uint8_t accuracy;
};

/**
 * @class current_time_service
 * The Current Time Service, with its mandatory Current Time characteristic.
 * @see https://www.bluetooth.org/docman/handlers/downloaddoc.ashx?doc_id=292957
 * @see https://www.bluetooth.com/specifications/gatt/viewer?attributeXmlFile=org.bluetooth.service.current_time.xml
 */
class current_time_service: public gatt::service
{
public:
    virtual ~current_time_service() override                      = default;

    current_time_service(current_time_service const&)             = delete;
    current_time_service(current_time_service &&)                 = delete;
    current_time_service& operator=(current_time_service const&)  = delete;
    current_time_service& operator=(current_time_service&&)       = delete;

    /** Construct a Current Time Service as a primary service. */
    current_time_service():
        current_time_service(gatt::attribute_type::primary_service)
    {
    }

    /**
     * Construct a Current Time Service object.
     *
     * @param attr_type Specify whether the service
     * is a primary or secondary service.
     */
    current_time_service(gatt::attribute_type attr_type):
        service(gatt::service_type::current_time_service, attr_type)
    {
        this->characteristic_add(this->current_time);
    }

    struct current_time current_time;
};

} // namespace service
} // namespace ble
