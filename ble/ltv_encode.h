/**
 * @file ble/ltv_encode.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * BLE advertising Length/Type/Value (LTV) encoding.
 */

#pragma once

#include "ble/gap_advertising_data.h"
#include "ble/gap_address.h"
#include "ble/gap_types.h"

#include <cstddef>
#include <cstdint>
#include <boost/endian/conversion.hpp>

namespace ble
{
namespace gap
{

/**
 * The number of bytes required to carry the type and length values.
 * This plus the size of the payload will be the resulting encoded length.
 */
inline constexpr size_t const ltv_header_length = 2u * sizeof(uint8_t);

/// The length octet counts the type octet, so the value is at most 254 octets.
inline constexpr size_t const ltv_value_length_max = UINT8_MAX - sizeof(gap::type);

/**
 * Each ltv_encode function appends one element (length, type, value) and
 * returns the number of octets appended. When the whole element does not fit
 * nothing is appended and 0 is returned.
 */

/// Append length octets of data; the caller has checked that they fit.
void ltv_encode_push_back(gap::advertising_data&    encoded,
                          void const*               data,
                          size_t                    length);

/// Whether an element with a value of length octets fits in encoded.
bool ltv_encode_fits(gap::advertising_data const& encoded, size_t length);

/// Encode a null terminated string, without its terminator; nullptr encodes
/// nothing.
size_t ltv_encode(gap::advertising_data&    encoded,
                  gap::type                 type,
                  char const*               char_string);

/**
 * Encode gap::type::device_address: 6 octets then the random flag octet.
 * @note This data type is for out of band data, such as for pairing; it is
 * not used in advertising data, whose PDU carries the device address.
 */
size_t ltv_encode_address(gap::advertising_data&    encoded,
                          ble::gap::address const&  address);

/// Encode data_length values of data_type, each little endian.
template <typename data_type>
std::size_t ltv_encode(gap::advertising_data&       encoded,
                       gap::type                    type,
                       data_type const*             data,
                       std::size_t                  data_length)
{
    std::size_t const length = data_length * sizeof(data_type);
    if (not ltv_encode_fits(encoded, length))
    {
        return 0u;
    }

    auto const begin_pointer = encoded.end_pointer();
    encoded.push_back(static_cast<uint8_t>(length + sizeof(gap::type)));
    encoded.push_back(static_cast<uint8_t>(type));

    for (std::size_t index = 0; index < data_length; ++index)
    {
        auto data_little = boost::endian::native_to_little(data[index]);
        ltv_encode_push_back(encoded, &data_little, sizeof(data_little));
    }

    return std::distance(begin_pointer, encoded.end_pointer());
}

/// Encode one value of data_type, little endian.
template <typename data_type>
std::size_t ltv_encode(gap::advertising_data&       encoded,
                       gap::type                    type,
                       data_type const&             data)
{
    return ltv_encode(encoded, type, &data, 1u);
}

} // namespace gap
} // namespace ble
