/**
 * @file float_to_string.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Floating point numeric conversions; primarily as part of printf conversions.
 */

#pragma once

#include <cstdint>
#include <cstring>
#include <type_traits>

#include "int_to_string.h"
#include "bit_manip.h"

/**
 * IEEE-754 floating point format:
 * half-float:      sign[ 16] exponent[ 15: 10] mantissa[  9:0]
 * float:           sign[ 32] exponent[ 30: 23] mantissa[ 22:0]
 * double:          sign[ 63] exponent[ 62: 52] mantissa[ 51:0]
 * long double:     sign[127] exponent[126:112] mantissa[111:0]
 *
 * Only doubles and long doubles need apply.
 * Actually, for now, we're just doing double.
 */

/**
 * To convert a double to hex:
 * bytes    reason
 * -----    --------------------------
 * 1        for leading signage.
 * 7 * 2    mantissa hex conversion digits.
 * 1        'p' separator.
 * 9        signed 16-bit conversion.
 * 1        zero terminator.
 * -----
 * 29       bytes total
 */
static constexpr size_t double_hex_conversion_size =
    1u + 7u * 2u + 2u + dec_conversion_size<int16_t> + 1u;

/// The fields of an IEEE-754 double, decoded.
struct double_parts
{
    /// The significand: the 52 fraction bits plus, for normal values only,
    /// the implicit leading '1' bit at bit 52.
    uint64_t mantissa;
    uint16_t exponent;                  ///< The biased exponent field.
    uint16_t sign;                      ///< 1 when negative.
};

static constexpr uint16_t double_exponent_bias = 1023u;
static constexpr uint16_t double_exponent_max  = 0x7ffu;  ///< inf and NaN.

/// The significand of a normal value is 53 bits: 1 + 13 hex digits.
static constexpr size_t double_significand_hex_digits = 14u;

inline double_parts double_extract_parts(double value)
{
    static_assert(sizeof(double) == sizeof(uint64_t));
    uint64_t u64_float = 0u;
    memcpy(&u64_float, &value, sizeof(u64_float));

    // bit_manip::value_get(value, bit_width, bit_pos_lo)
    uint64_t const fraction = bit_manip::value_get(u64_float, 52u, 0u);
    uint16_t const exponent =
        static_cast<uint16_t>(bit_manip::value_get(u64_float, 11u, 52u));

    // Zero and subnormal values (exponent 0), inf and NaN have no implicit
    // leading '1' bit.
    bool const is_normal = (exponent != 0u) and (exponent != double_exponent_max);
    uint64_t const implicit_1 = is_normal ? (uint64_t{1u} << 52u) : 0u;

    double_parts parts = {
        .mantissa = implicit_1 + fraction,
        .exponent = exponent,
        .sign     = static_cast<uint16_t>(bit_manip::value_get(u64_float, 1u, 63u)),
    };

    return parts;
}

/**
 * Convert a double to hex text: [sign]0x<significand>p<exponent>.
 *
 * The significand is written as 14 hex digits with the binary point after
 * the first digit: 1.0 is "0x10000000000000p+0", 0.5 is "0x10000000000000p-1".
 * The first digit is 1 for normal values and 0 for zero and subnormal values;
 * subnormal values have the exponent -1022 and zero has the exponent 0.
 * Infinity is written as "inf" and NaN as "nan", after the sign.
 *
 * @note conv_length, precision and fill_value are not implemented yet.
 *
 * @return size_t The number of chars placed into the buffer, not including
 * the zero terminator (like strlen). If the conversion does not fit then the
 * buffer is filled with overflow_fill chars and a zero terminator.
 */
inline size_t double_to_hex(char                    *buffer,
                            size_t                  length,
                            double                  double_value,
                            [[maybe_unused]] size_t conv_length = 0u,
                            [[maybe_unused]] size_t precision   = 6u,
                            [[maybe_unused]] char   fill_value  = '0',
                            char                    prefix_plus = 0)
{
    if (length == 0u) { return 0u; }

    double_parts const parts = double_extract_parts(double_value);

    // Convert into a buffer which always fits, then copy what fits.
    char   text[double_hex_conversion_size];
    size_t count = 0u;

    if (parts.sign != 0u)
    {
        text[count++] = '-';
    }
    else if (prefix_plus != 0)
    {
        text[count++] = prefix_plus;
    }

    if (parts.exponent == double_exponent_max)
    {
        char const* const name = (parts.mantissa == 0u) ? "inf" : "nan";
        memcpy(&text[count], name, 3u);
        count += 3u;
    }
    else
    {
        int16_t exponent = 0;
        if (parts.exponent != 0u)
        {
            exponent = static_cast<int16_t>(parts.exponent - double_exponent_bias);
        }
        else if (parts.mantissa != 0u)  // Subnormal.
        {
            exponent = static_cast<int16_t>(1 - double_exponent_bias);
        }

        text[count++] = '0';
        text[count++] = 'x';
        count += int_to_hex(&text[count], sizeof(text) - count,
                            parts.mantissa, double_significand_hex_digits, '0');
        text[count++] = 'p';
        count += int_to_dec(&text[count], sizeof(text) - count,
                            exponent, 1u, ' ', '+');
    }

    if (count >= length)
    {
        return conversion_overflow(buffer, length);
    }

    memcpy(buffer, text, count);
    buffer[count] = 0;
    return count;
}
