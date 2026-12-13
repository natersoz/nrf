/**
 * @file ble/service/battery_service.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * @see Bluetooth SIG Battery Service 1.1 (BAS).
 */

#pragma once

#include "ble/gatt_service.h"
#include "ble/gatt_descriptors.h"
#include "ble/gatt_enum_types.h"

namespace ble
{
namespace service
{

/**
 * @class battery_level
 * The Battery Level characteristic 0x2A19: the battery charge in percent,
 * [0:100]. Battery Service 1.1, 3.1.
 *
 * @todo Add the Characteristic Presentation Format
 * (Battery Service 1.1, 3.1.2.1):
 * When a device has more than one instance of the Battery service,
 * each Battery Level characteristic shall include a
 * Characteristic Presentation Format descriptor that has a
 * namespace/description value that is unique for that instance of
 * the Battery service.
 */
class battery_level: public gatt::characteristic
{
public:
    virtual ~battery_level() override                 = default;

    battery_level(battery_level const&)               = delete;
    battery_level(battery_level &&)                   = delete;
    battery_level& operator=(battery_level const&)    = delete;
    battery_level& operator=(battery_level&&)         = delete;

    battery_level() :
        gatt::characteristic(gatt::characteristic_type::battery_level,
                             gatt::properties::read  |
                             gatt::properties::notify),
        cccd(*this),
        battery_percentage_(0u)
    {
        this->descriptor_add(this->cccd);
    }

    virtual void const* data_pointer() const override {
        return &this->battery_percentage_;
    }

    virtual att::length_t data_length() const override {
        return sizeof(this->battery_percentage_);
    }

    gatt::client_characteristic_configuration_descriptor cccd;

    /// The largest battery level: 100 percent.
    static constexpr uint8_t const battery_percentage_max = 100u;

    /**
     * Set the battery level. If it has changed, notify the client.
     * @param battery_percentage The level in percent; values above
     *                           battery_percentage_max are set to it.
     */
    void write_battery_percentage(uint8_t battery_percentage);
    uint8_t read_battery_percentage() const;

private:
    uint8_t battery_percentage_;
};

/**
 * @class battery_power_state
 * The Battery Power State characteristic 0x2A1A: four 2-bit fields, from bit 0:
 * presence, discharging, charging and level.
 *
 * @note This characteristic is not part of the Battery Service: it was in an
 * early draft and was not adopted. Battery Service 1.1 has Battery Level
 * Status 0x2BED for this information. Clients which follow the specification
 * ignore it.
 *
 * @todo Consider adding the Characteristic Presentation Format 8-bit
 * to this characteristic.
 */
class battery_power_state: public gatt::characteristic
{
public:
    enum class presence
    {
        unknown         = 0,
        not_supported   = 1,
        not_present     = 2,
        present         = 3
    };

    enum class discharging
    {
        unknown         = 0,
        not_supported   = 1,
        not_discharging = 2,
        discharging     = 3
    };

    enum class charging
    {
        unknown         = 0,
        not_chargeable  = 1,
        not_charging    = 2,
        charging        = 3
    };

    enum class level
    {
        unknown         = 0,
        not_supported   = 1,
        good            = 2,
        critically_low  = 3
    };

    virtual ~battery_power_state() override                     = default;

    battery_power_state(battery_power_state const&)             = delete;
    battery_power_state(battery_power_state &&)                 = delete;
    battery_power_state& operator=(battery_power_state const&)  = delete;
    battery_power_state& operator=(battery_power_state&&)       = delete;

    battery_power_state() :
        gatt::characteristic(gatt::characteristic_type::battery_power_state,
                             gatt::properties::read  |
                             gatt::properties::notify),
        cccd(*this),
        battery_power_state_(0u)
    {
        this->descriptor_add(this->cccd);
    }

    virtual void const* data_pointer() const override {
        return &this->battery_power_state_;
    }

    virtual att::length_t data_length() const override {
        return sizeof(this->battery_power_state_);
    }

    /// Set the battery power state. If it has changed, notify the client.
    void write_battery_power_state(presence     present_state,
                                   discharging  discharging_state,
                                   charging     charging_state,
                                   level        level_state);

    presence    read_battery_power_presence() const;
    discharging read_battery_power_discharging() const;
    charging    read_battery_power_charging() const;
    level       read_battery_power_level() const;

    gatt::client_characteristic_configuration_descriptor cccd;

private:
    uint8_t battery_power_state_;
};

class battery_service: public gatt::service
{
public:
    virtual ~battery_service() override                 = default;

    battery_service(battery_service const&)             = delete;
    battery_service(battery_service &&)                 = delete;
    battery_service& operator=(battery_service const&)  = delete;
    battery_service& operator=(battery_service&&)       = delete;

    /** Construct a Battery Service as a primary service. */
    battery_service():
        service(gatt::service_type::battery_service,
                gatt::attribute_type::primary_service)
    {
    }

    /**
     * Construct a Battery Service as a primary or secondary service.
     *
     * @param attr_type Specify whether the battery service
     * is a primary or secondary service.
     */
    battery_service(gatt::attribute_type attr_type):
        service(gatt::service_type::battery_service, attr_type)
    {
    }
};

} // namespace service
} // namespace ble

