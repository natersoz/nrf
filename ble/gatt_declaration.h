/**
 * @file ble/gatt_declaration.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/uuid.h"
#include "ble/att.h"
#include "ble/gatt_enum_types.h"

#include <charconv>
#include <cstdint>
#include <cstddef>

namespace ble
{
namespace gatt
{

/**
 * @struct properties
 * The properties determine how a service, a characteristic or a descriptor
 * (also a characteristic) are handled. Typically this is one byte of fields
 * but may be 2 bytes if the extended flag is set.
 *
 * @see Bluetooth Core Specification 5.0, Volume 3, Part G
 * 3.3.1.1 Characteristic Properties,
 * Table 3.5: Characteristic Properties bit field
 */
struct properties
{
    ~properties()                               = default;

    properties(properties const&)               = default;
    properties(properties &&)                   = default;
    properties& operator=(properties const&)    = default;
    properties& operator=(properties&&)         = default;

    properties(): bits(0u), bits_ext(0u) {}

    explicit properties(uint16_t props): bits(0u), bits_ext(0u)
    {
        this->set(props);
    }

    enum : uint16_t
    {
        none                    = 0x0000,  // indicates not property set
        broadcast               = 0x0001,
        read                    = 0x0002,
        write_without_response  = 0x0004,
        write                   = 0x0008,
        read_write              = (read | write),   // 0x000a
        notify                  = 0x0010,
        indicate                = 0x0020,
        write_with_signature    = 0x0040,
        extended                = 0x0080,
        write_reliable          = 0x0100,
        write_aux               = 0x0200
    };

    void set(uint16_t props)
    {
        this->bits      = static_cast<uint8_t>(props >> 0u);
        this->bits_ext  = static_cast<uint8_t>(props >> 8u);
        this->bits     |= (this->bits_ext == 0u) ? none : extended;
    }

    uint16_t get() const
    {
        uint16_t prop_bits = this->bits_ext;
        prop_bits <<= 8u;
        prop_bits |= (prop_bits == 0u)? none : extended;
        prop_bits |= this->bits;
        return prop_bits;
    }

    /// Any form of write: Write Request or Command, signed, reliable or,
    /// for the user description, auxiliary.
    bool is_writable()   const {
        return this->get() & (write | write_without_response |
                              write_with_signature | write_reliable | write_aux);
    }
    bool is_readable()   const { return this->get() &  read; }
    bool is_read_write() const { return this->is_readable() and
                                        this->is_writable(); }

    uint8_t     bits;
    uint8_t     bits_ext;

    /**
     * Convert properties to a string.
     * The conversion form is: "0x0000 brwniNSRA"
     * (at most 17 bytes including the null terminator).
     *
     * @param begin The buffer into which the conversion will take place.
     * @param end   One past the valid buffer size; i.e. begin + length.
     *              The buffer must hold conversion_length bytes.
     *
     * @return std::to_chars_result The conversion result. ptr points to the
     *         null terminator, one past the last character converted.
     */
    std::to_chars_result to_chars(char *begin, char *end) const;
    static constexpr size_t const conversion_length = 17u;
};

/**
 * @struct declaration
 * Declarations contain the following:
 * - A set of properties.
 * - A handle which allows the declaration to be addressed.
 * - A ble::gatt::attribute_type 16-bit UUID representing the
 *   declaration type.
 */
struct declaration
{
    ~declaration()                              = default;

    declaration()                               = delete;
    declaration(declaration const&)             = default;
    declaration(declaration &&)                 = default;
    declaration& operator=(declaration const&)  = default;
    declaration& operator=(declaration&&)       = default;

    declaration(enum attribute_type attr_type, uint16_t props):
        properties(props),
        handle(ble::att::handle_invalid),
        attribute_type(attr_type)
    {}

    struct properties           properties;
    uint16_t                    handle;
    ble::gatt::attribute_type   attribute_type;

    /**
     * Convert ble::gatt::declaration to a string.
     * The conversion form is: "type: 0x0000 props: ", gatt::properties
     * 20 + properties::conversion_length, includes null terminator.
     *
     * @param begin The buffer into which the conversion will take place.
     * @param end   One past the valid buffer size; i.e. begin + length.
     *              The buffer must hold conversion_length bytes.
     *
     * @return std::to_chars_result The conversion result. ptr points to the
     *         null terminator, one past the last character converted.
     */
    std::to_chars_result to_chars(char *begin, char *end) const;
    static constexpr size_t const conversion_length = 20u +
        properties::conversion_length;
};

} // namespace gatt
} // namespace ble
