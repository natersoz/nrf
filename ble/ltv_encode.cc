/**
 * @file ble/ltv_encode.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * BLE advertising Length/Type/Value (LTV) encoding.
 */

#include "ble/ltv_encode.h"

#include <cstring>

namespace ble
{
namespace gap
{

void ltv_encode_push_back(gap::advertising_data&  encoded,
                          void const*             data,
                          size_t                  length)
{
    uint8_t const *data_ptr_8 = static_cast<uint8_t const*>(data);
    for ( ; length > 0; --length)
    {
        encoded.push_back(*data_ptr_8++);
    }
}

bool ltv_encode_fits(gap::advertising_data const& encoded, size_t length)
{
    return (length <= ltv_value_length_max) and
           (encoded.capacity() - encoded.size() >= length + ltv_header_length);
}

size_t ltv_encode(gap::advertising_data&    encoded,
                  gap::type                 type,
                  char const*               char_string)
{
    if (char_string == nullptr)
    {
        return 0u;
    }

    size_t const length = std::strlen(char_string);
    if (not ltv_encode_fits(encoded, length))
    {
        return 0u;
    }

    auto const begin_pointer = encoded.end_pointer();
    encoded.push_back(static_cast<uint8_t>(length + sizeof(gap::type)));
    encoded.push_back(static_cast<uint8_t>(type));
    ltv_encode_push_back(encoded, char_string, length);

    return std::distance(begin_pointer, encoded.end_pointer());
}

size_t ltv_encode_address(gap::advertising_data&    encoded,
                          ble::gap::address const&  address)
{
    size_t const length = ble::gap::address::length;
    if (not ltv_encode_fits(encoded, length))
    {
        return 0u;
    }

    // Core Specification Supplement, Part A, 1.16 LE Bluetooth Device Address:
    // the 6 address octets, least significant first, then an octet whose
    // bit 0 is set for a random address.
    using enum_address_type = enum ble::gap::address::type;
    uint8_t const random_flag =
        (address.type == enum_address_type::public_device) ? 0u : 1u;

    auto const begin_pointer = encoded.end_pointer();
    encoded.push_back(static_cast<uint8_t>(length + sizeof(gap::type)));
    encoded.push_back(static_cast<uint8_t>(gap::type::device_address));
    ltv_encode_push_back(encoded,
                         address.octets.data(),
                         ble::gap::address::octet_length);
    encoded.push_back(random_flag);

    return std::distance(begin_pointer, encoded.end_pointer());
}

} // namespace gap
} // namespace ble
