/**
 * @file ble/uuid.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include <boost/uuid/uuid.hpp>
#include "ble/gatt_enum_types.h"

#include <array>
#include <charconv>
#include <cstdint>

namespace ble
{
namespace att
{

/**
 * @struct ble::att::uuid
 * The bluetooth base UUID:
 * 00000000-0000-1000-8000-00805f9b34fb
 *
 * When a short 16-bit UUID is sent with value 0x2A01, it fits into
 * the Bluetooth base UUID as:
 * 00002a01-0000-1000-8000-00805f9b34fb
 * @note UUIDs are generally encoded in big-endian order.
 *       That is how this class contains the UUID: big-endian.
 * @note The Nordic softdevice holds 128-bit UUIDs little endian;
 *       use reverse() to convert. @see ble_types.h ble_uuid128_t.
 *
 * The Bluetooth SIG allocates the 16-bit values to services, units,
 * attribute types, descriptors, characteristics, member services and so on;
 * @see the Bluetooth SIG Assigned Numbers, from whose uuids YAML files
 * scripts/gen_gatt_enum_types.py generates ble/gatt_enum_types.h.
 *
 * @cite Townsend, Kevin; Cuf, Carles; Akiba; Davidson, Robert.
 * Getting Started with Bluetooth Low Energy: Tools and Techniques for
 * Low-Power Networking. Chapter 4, Kindle location 1241.
 */
struct uuid: public boost::uuids::uuid
{
    using super = boost::uuids::uuid;
    using super::super;

    ~uuid() = default;

    /** The default ctor fills the uuid with zeroes. */
    uuid();

    /** Constructor for ble::att::uuid from a boost uuid. */
    uuid(boost::uuids::uuid const &other);

    /**
     * Create a ble::att::uuid from a 16-bit or 32-bit unsigned integer.
     *
     * @example When converting a 16-bit uuid to a 128-bit ble::att::uuid
     * The 16-bit uuid 0x2A01 the result ble::att::uuid will be:
     * 00002a01-0000-1000-8000-00805f9b34fb
     * @cite Heydon, Robin "Bluetooth Low Energy: The Developer's Handbook"
     *       10.2.3. Attribute Type, p. 190
     *
     * @note explicit: an integer, such as a handle, does not silently
     * convert to a uuid.
     *
     * @param uuid_32 The short uuid, either 16-bit or 32-bit.
     */
    explicit uuid(uint32_t uuid_32);

    uuid(ble::gatt::attribute_type      attribute_type);
    uuid(ble::gatt::descriptor_type     descriptor_type);
    uuid(ble::gatt::characteristic_type characteristic_type);
    uuid(ble::gatt::service_type        service_type);
    uuid(ble::gatt::units_type          units_type);

    uuid(uuid const&)               = default;
    uuid(uuid &&)                   = default;
    uuid& operator=(uuid const&)    = default;
    uuid& operator=(uuid&&)         = default;

    /**
     * The Bluetooth LE Base UUID.
     * @note 16-bit uuid shortened values are encoded into
     *       bytes [2:3] in big-endian order.
     * @note 32-bit uuid shortened values are encoded into
     *       bytes [0:3] in big-endian order.
     */
    static constexpr boost::uuids::uuid const base
    {{
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00,
        0x10, 0x00,
        0x80, 0x00,
        0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB
    }};

    /**
     * For BLE uuids the base starts 4 bytes into the UUID.
     * @see struct ble::uuid comments.
     */
    static constexpr size_t const base_offset = sizeof(uint32_t);

    /**
     * Determine if the UUID is a BLE assigned value.
     * @retval true  The uuid is a BLE assigned value.
     * @retval false The uuid is a vendor specific value.
     */
    bool is_ble() const;

    /**
     * @return uint16_t The unsigned 16-bit value corresponding to a BLE
     * shortened uuid. Only meaningful when is_ble() and get_u32() is at most
     * UINT16_MAX; otherwise it is two octets from within the uuid.
     */
    uint16_t get_u16() const;

    /**
     * @return uint32_t The unsigned 32-bit value corresponding to a BLE
     * shortened uuid.
     */
    uint32_t get_u32() const;

    /**
     * Reverse the byte order of the uuid.
     * @note Using the Nordic softdevice calls requires the use of this
     * function as Nordic parses vendor specific uuids little endian.
     *
     * @return uuid The byte reversed uuid.
     */
    uuid reverse() const;

    /**
     * Convert the UUID to a null-terminated character string.
     * The form, in lower case, is: "00000000-0000-1000-8000-00805f9b34fb".
     *
     * @param begin The buffer into which the conversion will take place.
     * @param end   One past the valid buffer size; i.e. begin + length.
     *
     * @return std::to_chars_result The result of the character conversion.
     *         ptr points to the null terminator, one past the last character
     *         converted. ec is std::errc::value_too_large when the buffer is
     *         shorter than conversion_length; nothing is then written.
     */
    std::to_chars_result to_chars(char *begin, char *end) const;

    /**
     * The length required of the conversion buffer passed into to_chars()
     * in order for the conversion to succeed.
     * 16 bytes * 2 chars / byte = 32 chars.
     *  4 hyphens                =  4 chars.
     *  null terminator          =  1 char.
     */
    static constexpr size_t const conversion_length = 37u;
};

} // namespace att
} // namespace ble
