/**
 * @file ble/gap_address.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "utility/array_u8_to_chars.h"

#include <array>
#include <charconv>
#include <cstdint>
#include <cstddef>

namespace ble
{
namespace gap
{

/**
 * @class ble::gap::address
 * Encapsulate the Bluetooth Address BD_ADDR structure.
 *
 * BLUETOOTH SPECIFICATION Version 5.0 | Vol 3, Part H, page 2355
 * Figure 3.15: Identity Address Information Packet
 *
 * 1.2 BLUETOOTH DEVICE ADDRESSING
 * Each Bluetooth device shall be allocated a unique 48-bit Bluetooth device
 * address (BD_ADDR).
 */
struct address
{
    /// The number of octets in the BD_ADDR structure.
    static constexpr size_t const octet_length = 6u;

    /// The total length of the BD_ADDR structure which contains the 48 bits
    /// of address octets and the 8 bits of type information.
    static constexpr size_t const length = octet_length + 1u;

    /**
     * @enum type
     * The bluetooth BD_ADDR type.
     *
     * @see BLUETOOTH SPECIFICATION Version 5.0 | Vol 6, Part B page 2556
     * 1.3 DEVICE ADDRESS
     */
    enum class type: uint8_t
    {
        /// Bluetooth core specification, 1.3.1 Public Device Address
        public_device                   = 0x00,

        /// Bluetooth core specification, 1.3.2.1 Static Device Address
        random_static                   = 0x01,

        /// Bluetooth core specification,
        /// 1.3.2.2 Private Device Address Generation
        /// 1.3.2.3 Private Device Address Resolution
        random_private_resolvable       = 0x02,

        /// Bluetooth core specification,
        /// 1.3.2.2 Private Device Address Generation
        /// 1.3.2.3 Private Device Address Resolution
        random_private_non_resolvable   = 0x03,

        /// No address: an extended advertiser may omit its address.
        /// Bluetooth core specification Version 5.0 | Vol 2, Part E,
        /// 7.7.65.13 LE Extended Advertising Report Event: 0xFF;
        /// the Nordic softdevice reports it as 0x7F.
        anonymous                       = 0x7F,
    };

    ~address()                                  = default;

    address(address const&)                     = default;
    address(address &&)                         = default;
    address& operator=(address const&)          = default;
    address& operator=(address&&)               = default;

    /// The default address is the all zeros public device address.
    address(): type(type::public_device), octets{} {}

    /// The octets are kept as given; see is_valid().
    address(std::array<uint8_t, octet_length> const& addr, type addr_type)
    :   type(addr_type),
        octets(addr)
    {
    }

    /// The octets are kept as given; see is_valid().
    address(uint8_t const *addr, uint8_t addr_type):
        type(static_cast<enum type>(addr_type)),
        octets{addr[0], addr[1], addr[2], addr[3], addr[4], addr[5]}
    {
    }

    /// Addresses are equal when both their type and octets are equal.
    bool operator==(address const& other) const
    {
        return (this->type == other.type) and (this->octets == other.octets);
    }

    bool operator!=(address const& other) const { return not(*this == other); }

    /**
     * @return bool true if the two most significant bits of the address,
     * octets[5], match the random address type:
     * - random_static:                 '11' (1.3.2.1 Static Device Address)
     * - random_private_resolvable:     '01' (1.3.2.2 Private Device Address)
     * - random_private_non_resolvable: '00' (1.3.2.2 Private Device Address)
     * A public device address may have any value. An anonymous address or
     * a type value which is not one of the address types is not valid.
     */
    bool is_valid() const
    {
        uint8_t const msbits = this->octets[octet_length - 1u] & 0xC0u;
        switch (this->type)
        {
        case type::public_device:                   return true;
        case type::random_static:                   return msbits == 0xC0u;
        case type::random_private_resolvable:       return msbits == 0x40u;
        case type::random_private_non_resolvable:   return msbits == 0x00u;
        case type::anonymous:                       return false;
        default:                                    return false;
        }
    }

    /// The length of the buffer required by to_chars(), including the
    /// null terminator: "c7:25:d4:f6:ae:2e".
    static constexpr size_t const chars_length =
        utility::array_uint8_conversion_size<octet_length>;

    /**
     * Into the buffer [begin, end) write the address as text, most
     * significant octet first; octets[5] is printed first. This is the
     * order other tools (sniffers, phones) display the address in.
     *
     * @return std::to_chars_result The result of the conversion;
     *         errc::value_too_large if the buffer is shorter than chars_length.
     */
    std::to_chars_result to_chars(char* begin, char* end) const
    {
        std::array<uint8_t, octet_length> msb_first;
        for (size_t index = 0u; index < octet_length; ++index)
        {
            msb_first[index] = this->octets[octet_length - 1u - index];
        }
        return utility::to_chars(msb_first, begin, end);
    }

    enum type                         type;
    std::array<uint8_t, octet_length> octets;
};

} // namespace gap
} // namespace ble
