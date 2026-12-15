/**
 * @file int_to_string.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Integer to string conversions.
 *
 * @todo These inline template implementations need to be implemented
 * in a .cc file - they are using up program space by being scattered about
 * with multiple implementations.
 */

#pragma once

#include <cstdint>
#include <cstddef>
#include <type_traits>
#include <limits>
#include <algorithm>
#include <cstring>

/**
 * Convert a 4-bit value to a char hexadecimal representation.
 *
 * @param nybble The value to convert from a 4-bit unsigned value.
 * @param upper_case Sets the range of the output char:
 *        true:  [0-9, A-F].
 *        false: [0-9, a-f].
 * @return char The ASCII representation of the nybble.
 */
char nybble_to_char(uint8_t nybble, bool upper_case = false);

/// Each hex digit occupies 4 bits of the integer value.
static constexpr size_t const hex_bits_per_digit = 4u;

/**
 * When a conversion overflow occurs fill the buffer with this char value.
 * The conversion is useless and should be flagged for easy identification.
 */
static constexpr char const overflow_fill = '-';

/**
 * The number of bytes to allocate for a hex conversion buffer.
 * Add one for the null terminator.
 */
template <typename int_type>
static constexpr size_t hex_conversion_size = (sizeof(int_type) * 2u) + 1u;

/**
 * The number of bytes to allocate for a decimal (base 10) conversion buffer.
 * Use the hex_conversion_size * 16 / 10 since this is the ratio by which
 * base 10 is less efficient in representation.
 * Add 1 for the leading +/- sign
 * Add 1 for the null terminator.
 */
template <typename int_type>
static constexpr size_t dec_conversion_size =
    (((hex_conversion_size<int_type> - 1u) * 16u) / 10u) + 2u;

/**
 * Determine the number of hex digits required to represent an unsigned
 * integer value.
 *
 * @param uint_value The unsigned integer value to convert to an array of hex chars.
 *
 * @return size_t The number of digits required to represent the unsigned value.
 * @example 0x012345 requires 5 digits. The leading zero is ignored.
 */
template<typename uint_type>
inline size_t hex_digits_required(uint_type uint_value)
{
    // Forbid this operation on signed types.
    static_assert(std::numeric_limits<decltype(uint_value)>::is_signed == false);

    // The number of digits required is always >= 1.
    size_t hex_digit_count = 1u;

    // hex_value_limit will be 1 greater than the max value that can fit within
    // the allocated hex digits.
    decltype(uint_value) value_limit = 0x1u << hex_bits_per_digit;

    // Note: in the case of all 'ff' the value_limit value will become zero when
    // the hex value fits within the hex digit count. This is the expected result.
    for ( ; value_limit != 0u; value_limit <<= hex_bits_per_digit, ++hex_digit_count)
    {
        // Since value_limit is max(uint_value) + 1, compare as > (not >=).
        if (value_limit > uint_value)
        {
            break;
        }
    }

    return hex_digit_count;
}

/**
 * Fill the buffer with overflow_fill characters and a zero terminator.
 * @return size_t The number of overflow_fill characters written.
 */
inline size_t conversion_overflow(char *buffer, size_t length)
{
    size_t const capacity = length - 1u;
    memset(buffer, overflow_fill, capacity);
    buffer[capacity] = 0;
    return capacity;
}

/**
 * Convert an integer value to a string of base 16 character values.
 * The string is null terminated; occupying one byte of the user supplied buffer.
 *
 * @tparam int_type The integer type being passed in for conversion.
 *
 * @param buffer The user supplied output buffer of char values.
 * @param length The length of the output buffer, including the terminator.
 * @param int_value The integer value to convert to chars.
 *                  Signed values are converted as their unsigned equivalent.
 * @param conv_length The requested minimum length, in chars, of the conversion.
 *                    Limited to length - 1.
 * @param fill_value The padding value inserted before the digits to reach
 *                   conv_length.
 *
 * @return size_t The number of chars placed into the conversion buffer,
 * not including the zero terminator (like strlen).
 * The user supplied buffer is never overflowed. If the digits do not fit
 * then the buffer is filled with overflow_fill chars.
 */
template<typename int_type>
inline size_t int_to_hex(char      *buffer,
                         size_t    length,
                         int_type  int_value,
                         size_t    conv_length = 0u,
                         char      fill_value  = '0')
{
    if (length == 0u) { return 0u; }

    using uint_type = typename std::make_unsigned<int_type>::type;
    auto uint_value = static_cast<uint_type>(int_value);

    size_t const capacity = length - 1u;
    size_t const digits   = hex_digits_required(uint_value);
    if (digits > capacity)
    {
        return conversion_overflow(buffer, length);
    }

    size_t const conv_count = std::min(std::max(conv_length, digits), capacity);
    char *ptr = buffer + conv_count;
    *ptr = 0;

    for (size_t digit = 0u; digit < digits; ++digit)
    {
        *--ptr = nybble_to_char(static_cast<uint8_t>(uint_value));
        uint_value >>= hex_bits_per_digit;
    }

    while (ptr > buffer)
    {
        *--ptr = fill_value;
    }

    return conv_count;
}

/**
 * Convert an integer value to a string of base 10 character values.
 * The string is null terminated; occupying one byte of the user supplied buffer.
 *
 * @tparam int_type The integer type being passed in for conversion.
 *
 * @param buffer The user supplied output buffer of char values.
 * @param length The length of the output buffer, including the terminator.
 * @param int_value The integer value to convert to chars.
 * @param conv_length The requested minimum length, in chars, of the conversion.
 *                    Limited to length - 1.
 * @param fill_value The padding value inserted to reach conv_length.
 *                   With '0' the sign precedes the padding, as printf does.
 * @param prefix_plus If non-zero, this character ('+' or ' ', as with printf)
 *                    precedes values which are not negative.
 *
 * @return size_t The number of chars placed into the conversion buffer,
 * not including the zero terminator (like strlen).
 * The user supplied buffer is never overflowed. If the conversion does not
 * fit then the buffer is filled with overflow_fill chars.
 */
template<typename int_type>
inline size_t int_to_dec(char      *buffer,
                         size_t    length,
                         int_type  int_value,
                         size_t    conv_length = 0u,
                         char      fill_value  = ' ',
                         char      prefix_plus = 0)
{
    if (length == 0u) { return 0u; }

    // Convert the magnitude as unsigned: negating the most negative value
    // of a signed type overflows.
    using uint_type = typename std::make_unsigned<int_type>::type;
    bool      is_negative = false;
    uint_type magnitude   = static_cast<uint_type>(int_value);
    if constexpr (std::is_signed<int_type>::value)
    {
        is_negative = (int_value < 0);
        if (is_negative)
        {
            magnitude = static_cast<uint_type>(uint_type{0u} - magnitude);
        }
    }

    char const prefix_value = is_negative ? '-' : prefix_plus;

    // The digits, least significant first.
    char   digits[std::numeric_limits<uint_type>::digits10 + 1];
    size_t digit_count = 0u;
    do
    {
        digits[digit_count++] = static_cast<char>('0' + (magnitude % 10u));
        magnitude /= 10u;
    } while (magnitude != 0u);

    size_t const capacity   = length - 1u;
    size_t const char_count = digit_count + ((prefix_value != 0) ? 1u : 0u);
    if (char_count > capacity)
    {
        return conversion_overflow(buffer, length);
    }

    size_t const conv_count = std::min(std::max(conv_length, char_count), capacity);
    size_t       fill_count = conv_count - char_count;
    char         *ptr       = buffer;

    if ((prefix_value != 0) and (fill_value == '0'))
    {
        *ptr++ = prefix_value;
    }

    for ( ; fill_count > 0u; --fill_count)
    {
        *ptr++ = fill_value;
    }

    if ((prefix_value != 0) and (fill_value != '0'))
    {
        *ptr++ = prefix_value;
    }

    while (digit_count > 0u)
    {
        *ptr++ = digits[--digit_count];
    }

    *ptr = 0;
    return conv_count;
}
