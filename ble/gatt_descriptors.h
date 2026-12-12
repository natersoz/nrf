/**
 * @file ble/gatt_descriptors.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/att.h"
#include "ble/gatt_attribute.h"
#include "ble/gatt_enum_types.h"

#include <cstddef>
#include <cstdint>

namespace ble
{
namespace gatt
{

struct characteristic;

/**
 * @struct descriptor_base
 * All descriptors should inherit from this base object.
 *
 * @details
 * In the BLE specification descriptors are merely a kind of characteristic.
 * Here there is a distinction in that descriptors are associated with a
 * specific characteristic, and most importantly act upon a characteristic.
 * Therefore, in this implementation, descriptors maintain a pointer to the
 * characteristic to which they are associated.
 */
struct descriptor_base: public ble::gatt::attribute
{
    virtual ~descriptor_base() override                   = default;

    descriptor_base(descriptor_base const&)               = delete;
    descriptor_base(descriptor_base &&)                   = delete;
    descriptor_base& operator=(descriptor_base const&)    = delete;
    descriptor_base& operator=(descriptor_base&&)         = delete;

    /**
     * The default ctor creates a descriptor with undefined context and usage.
     * These can be defined later and is useful in the GATT client scenarios.
     */
    descriptor_base():
        attribute(attribute_type::undefined, 0u),
        characteristic_ptr(nullptr),
        typed(false)
    {
    }

    descriptor_base(ble::gatt::characteristic&  characteristic,
                    ble::gatt::attribute_type   attr_type,
                    uint16_t                    property_bits)
    :
        attribute(attr_type, property_bits),
        characteristic_ptr(&characteristic),
        typed(true)
    {
    }

    /**
     * Whether this descriptor was constructed as the class which its
     * attribute type names: cccd, sccd, cpfd, cud or another derived class.
     * A GATT client creates its descriptors with the default constructor and
     * sets the attribute type when the descriptor is discovered; such a
     * descriptor is a plain descriptor_base and must not be cast to the class
     * which its attribute type names.
     */
    bool is_typed() const { return this->typed; }

    characteristic* characteristic_ptr;

private:
    bool const typed;
};

struct cud: public descriptor_base
{
    virtual ~cud() override     = default;

    cud()                       = delete;
    cud(cud const&)             = delete;
    cud(cud &&)                 = delete;
    cud& operator=(cud const&)  = delete;
    cud& operator=(cud&&)       = delete;

    cud(ble::gatt::characteristic&  characteristic,
        char const*                 string_ptr,
        att::length_t               string_length)
    :
        descriptor_base(
            characteristic,
            ble::gatt::attribute_type::characteristic_user_description,
            ble::gatt::properties::read),
        user_string_ptr(string_ptr),
        user_string_length(string_length)
    {
    }

    virtual void const* data_pointer() const override {
        return static_cast<void const*>(user_string_ptr);
    }

    virtual att::length_t data_length() const override {
        return user_string_length;
    }

    char const*   const user_string_ptr;
    att::length_t const user_string_length;
};

using characteristic_user_descriptor = cud;

/**
 * @struct cpfd, characteristic presentation format descriptor
 */
struct cpfd: public descriptor_base
{
    /// The descriptor value length: format, exponent, unit, name space and
    /// description. Bluetooth Core Specification Vol 3, Part G, 3.3.3.5.
    static constexpr std::size_t const value_length = 7u;

    /// The name space of the Bluetooth SIG Assigned Numbers.
    static constexpr uint8_t  const name_space_bluetooth_sig = 0x01u;

    /// The description "unknown" within the Bluetooth SIG name space.
    static constexpr uint16_t const description_unknown      = 0x0000u;

    virtual ~cpfd() override      = default;

    cpfd()                        = delete;
    cpfd(cpfd const&)             = delete;
    cpfd(cpfd &&)                 = delete;
    cpfd& operator=(cpfd const&)  = delete;
    cpfd& operator=(cpfd&&)       = delete;

    cpfd(ble::gatt::characteristic& characteristic,
         ble::gatt::format          presentation_format,
         int8_t                     presentation_exponent,
         ble::gatt::units_type      presentation_units,
         uint8_t                    presentation_name_space  = name_space_bluetooth_sig,
         uint16_t                   presentation_description = description_unknown)
    :
         descriptor_base(
            characteristic,
            ble::gatt::attribute_type::characteristic_presentation_format,
            ble::gatt::properties::read),
        format(presentation_format),
        exponent(presentation_exponent),
        units(presentation_units),
        name_space(presentation_name_space),
        description(presentation_description)
    {
        uint16_t const unit = static_cast<uint16_t>(this->units);
        this->value[0] = static_cast<uint8_t>(this->format);
        this->value[1] = static_cast<uint8_t>(this->exponent);
        this->value[2] = static_cast<uint8_t>(unit);
        this->value[3] = static_cast<uint8_t>(unit >> 8u);
        this->value[4] = this->name_space;
        this->value[5] = static_cast<uint8_t>(this->description);
        this->value[6] = static_cast<uint8_t>(this->description >> 8u);
    }

    cpfd(ble::gatt::characteristic& characteristic,
         ble::gatt::format          presentation_format,
         ble::gatt::units_type      presentation_units)
    :
        cpfd(characteristic, presentation_format, 0, presentation_units)
    {
    }

    virtual void const* data_pointer() const override {
        return static_cast<void const*>(this->value);
    }

    virtual att::length_t data_length() const override {
        return value_length;
    }

    ble::gatt::format       const format;
    int8_t                  const exponent;
    ble::gatt::units_type   const units;
    uint8_t                 const name_space;   ///< 0x01: Bluetooth SIG Assigned Numbers.

    /**
     * An enumerated value from the name space, which tells apart several
     * characteristics of the same type, such as "first", "left" or "inside".
     * 0x0000 is "unknown" in the Bluetooth SIG name space.
     */
    uint16_t                const description;

private:
    /// The descriptor value as sent over the air, little endian.
    uint8_t value[value_length];
};

using characteristic_presentation_format_descriptor = cpfd;

/**
 * @struct cccd, client characteristic configuration descriptor
 */
struct cccd: public descriptor_base
{
    static constexpr uint16_t const notification_enable = 0x01;
    static constexpr uint16_t const indication_enable   = 0x02;

    virtual ~cccd() override        = default;

    cccd()                          = delete;
    cccd(cccd const&)               = delete;
    cccd(cccd &&)                   = delete;
    cccd& operator=(cccd const&)    = delete;
    cccd& operator=(cccd&&)         = delete;

    cccd(ble::gatt::characteristic &characteristic)
    :
        descriptor_base(
            characteristic,
            ble::gatt::attribute_type::client_characteristic_configuration,
            ble::gatt::properties::read_write),
        configuration_bits(0u)
    {
    }

    bool notifications_enabled() const {
        return bool(configuration_bits & notification_enable);
    }

    bool indications_enabled() const {
        return bool(configuration_bits & indication_enable);
    }

    virtual void const* data_pointer() const override {
        return static_cast<void const*>(&configuration_bits);
    }

    virtual att::length_t data_length() const override {
        return sizeof(configuration_bits);
    }

    /**
     * @todo @bug There needs to be a set of configuration bits for each
     * client connection made to the server.
     * @note There is one set for the connectable. It is cleared upon disconnect,
     * and set again if the BLE stack restores it for a bonded client;
     * @see service_container::cccd_reset(), service_container::cccd_set().
     */
    uint16_t configuration_bits;
};

using client_characteristic_configuration_descriptor = cccd;

/**
 * @struct sccd, server characteristic configuration descriptor
 */
struct sccd: public descriptor_base
{
    static constexpr uint16_t const broadcasts_enable = 0x01;

    virtual ~sccd() override        = default;

    sccd()                          = delete;
    sccd(sccd const&)               = delete;
    sccd(sccd &&)                   = delete;
    sccd& operator=(sccd const&)    = delete;
    sccd& operator=(sccd&&)         = delete;

    sccd(characteristic &characteristic)
    :
        descriptor_base(
            characteristic,
            attribute_type::server_characteristic_configuration,
            properties::read_write),
        configuration_bits(0u)
    {
    }

    bool broadcasts_enabled() const {
        return bool(configuration_bits & broadcasts_enable);
    }

    virtual void const* data_pointer() const override {
        return static_cast<void const*>(&configuration_bits);
    }

    virtual att::length_t data_length() const override {
        return sizeof(configuration_bits);
    }

    uint16_t configuration_bits;
};

using server_characteristic_configuration_descriptor = sccd;

} // namespace gatt
} // namespace ble
