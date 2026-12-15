/**
 * @file vwritef.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * A variable argument printf like writer interface.
 *
 * Not implemented:
 * + Precision; precision values, including '.*', are read and ignored.
 * + Octal conversion; 'o' converts to hex.
 * + Floating point; the argument is read and the conversion text is
 *   written as is. Also for unknown conversions, which read no argument.
 * + Upper case hex digits; 'X' converts to lower case.
 * + Widths longer than the conversion buffer are truncated.
 */

#include "vwritef.h"
#include "format_conversion.h"
#include "int_to_string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

using signed_size_t = typename std::make_signed<size_t>::type;

static size_t convert_char(io::output_stream&       os,
                           va_list&                 args)
{
    int const int_value = va_arg(args, int);
    char const value = static_cast<char>(int_value);
    return os.write(&value, sizeof(value));
}

static size_t write_padding(io::output_stream& os, size_t length, char pad_value)
{
    size_t n_written = 0u;
    for (; length > 0u; --length)
    {
        n_written += os.write(&pad_value, sizeof(pad_value));
    }

    return n_written;
}

static bool is_left_justified(format_conversion const& conversion)
{
    return (conversion.width_state == format_conversion::modifier_state::is_specified) and
           (conversion.justification == format_conversion::justification::left);
}

static size_t convert_string(io::output_stream&         os,
                             format_conversion const&   conversion,
                             va_list&                   args)
{
    size_t n_write = 0u;

    // Set string_ptr to the pointer obtained from va_arg;
    // this is the pointer to the beginning of the zero terminated string.
    char const *string_ptr = va_arg(args, char const *);
    if (string_ptr == nullptr)
    {
        string_ptr = "(null)";
    }

    if ((conversion.width_state == format_conversion::modifier_state::is_specified) and
        (conversion.justification == format_conversion::justification::right))
    {
        size_t const string_length = strnlen(string_ptr, conversion.width);
        if (conversion.width > static_cast<signed_size_t>(string_length))
        {
            size_t const pad_length = conversion.width - string_length;
            n_write += write_padding(os, pad_length, ' ');
        }
    }

    for (; *string_ptr != 0; ++string_ptr)
    {
        n_write += os.write(string_ptr, sizeof(*string_ptr));
    }

    if (is_left_justified(conversion) and
        (conversion.width > static_cast<signed_size_t>(n_write)))
    {
        size_t const pad_length = conversion.width - n_write;
        n_write += write_padding(os, pad_length, ' ');
    }

    return n_write;
}

/**
 * Write a converted integer from the buffer; when left justified pad with
 * spaces after the conversion.
 */
static size_t write_conversion(io::output_stream&       os,
                               format_conversion const& conversion,
                               char const*              buffer,
                               size_t                   n_conv)
{
    size_t n_write = os.write(buffer, n_conv);
    if (is_left_justified(conversion) and
        (conversion.width > static_cast<signed_size_t>(n_conv)))
    {
        n_write += write_padding(os, conversion.width - n_conv, ' ');
    }
    return n_write;
}

/// The conversion width for right justified integer conversions;
/// left justified conversions are padded by write_conversion().
static size_t right_justified_width(format_conversion const& conversion)
{
    return is_left_justified(conversion) ? 0u : static_cast<size_t>(conversion.width);
}

template <typename int_type>
static size_t write_dec(io::output_stream&          os,
                        format_conversion const&    conversion,
                        int_type                    int_value)
{
    char buffer[dec_conversion_size<int_type>];
    size_t const n_conv = int_to_dec(buffer,
                                     sizeof(buffer),
                                     int_value,
                                     right_justified_width(conversion),
                                     is_left_justified(conversion) ? ' ' : conversion.pad_value,
                                     conversion.prepend_value);

    return write_conversion(os, conversion, buffer, n_conv);
}

template <typename int_type>
static size_t write_hex(io::output_stream&          os,
                        format_conversion const&    conversion,
                        int_type                    int_value)
{
    char buffer[hex_conversion_size<int_type>];
    size_t const n_conv = int_to_hex(buffer,
                                     sizeof(buffer),
                                     int_value,
                                     right_justified_width(conversion),
                                     is_left_justified(conversion) ? ' ' : conversion.pad_value);

    return write_conversion(os, conversion, buffer, n_conv);
}

/**
 * Convert an integer to int or long long (unsigned int or unsigned long long
 * for unsigned types), so that there are only two instantiations of each
 * conversion function.
 */
template <typename int_type>
static auto widen(int_type value)
{
    constexpr bool const is_signed = std::is_signed<int_type>::value;
    if constexpr (sizeof(int_type) <= sizeof(int))
    {
        using wide_type = typename std::conditional<is_signed, int, unsigned int>::type;
        return static_cast<wide_type>(value);
    }
    else
    {
        using wide_type = typename std::conditional<is_signed, long long int,
                                                    unsigned long long int>::type;
        return static_cast<wide_type>(value);
    }
}

/**
 * Read a signed integer argument of the type given by the length modifier,
 * then write it with the writer function.
 */
template <typename writer_type>
static size_t convert_signed(io::output_stream&         os,
                             format_conversion const&   conversion,
                             va_list&                   args,
                             writer_type                writer)
{
    switch (conversion.length_modifier)
    {
    case format_conversion::length_modifier::hh:
        return writer(os, conversion, widen(static_cast<signed char>(va_arg(args, int))));
    case format_conversion::length_modifier::h:
        return writer(os, conversion, widen(static_cast<short int>(va_arg(args, int))));
    case format_conversion::length_modifier::l:
        return writer(os, conversion, widen(va_arg(args, long int)));
    case format_conversion::length_modifier::ll:
        return writer(os, conversion, widen(va_arg(args, long long int)));
    case format_conversion::length_modifier::j:
        return writer(os, conversion, widen(va_arg(args, intmax_t)));
    case format_conversion::length_modifier::z:
        return writer(os, conversion, widen(va_arg(args, std::make_signed<size_t>::type)));
    case format_conversion::length_modifier::t:
        return writer(os, conversion, widen(va_arg(args, ptrdiff_t)));
    default:
        return writer(os, conversion, widen(va_arg(args, int)));
    }
}

/// Read an unsigned integer argument; @see convert_signed().
template <typename writer_type>
static size_t convert_unsigned(io::output_stream&           os,
                               format_conversion const&     conversion,
                               va_list&                     args,
                               writer_type                  writer)
{
    switch (conversion.length_modifier)
    {
    case format_conversion::length_modifier::hh:
        return writer(os, conversion, widen(static_cast<unsigned char>(va_arg(args, unsigned int))));
    case format_conversion::length_modifier::h:
        return writer(os, conversion, widen(static_cast<unsigned short int>(va_arg(args, unsigned int))));
    case format_conversion::length_modifier::l:
        return writer(os, conversion, widen(va_arg(args, unsigned long int)));
    case format_conversion::length_modifier::ll:
        return writer(os, conversion, widen(va_arg(args, unsigned long long int)));
    case format_conversion::length_modifier::j:
        return writer(os, conversion, widen(va_arg(args, uintmax_t)));
    case format_conversion::length_modifier::z:
        return writer(os, conversion, widen(va_arg(args, size_t)));
    case format_conversion::length_modifier::t:
        return writer(os, conversion, widen(va_arg(args, std::make_unsigned<ptrdiff_t>::type)));
    default:
        return writer(os, conversion, widen(va_arg(args, unsigned int)));
    }
}

static size_t convert_int_to_dec(io::output_stream&         os,
                                 format_conversion const&   conversion,
                                 va_list&                   args)
{
    return convert_signed(os, conversion, args,
        [](io::output_stream& out, format_conversion const& conv, auto value)
        { return write_dec(out, conv, value); });
}

static size_t convert_uint_to_dec(io::output_stream&        os,
                                  format_conversion const&  conversion,
                                  va_list&                  args)
{
    return convert_unsigned(os, conversion, args,
        [](io::output_stream& out, format_conversion const& conv, auto value)
        { return write_dec(out, conv, value); });
}

static size_t convert_int_to_hex(io::output_stream&         os,
                                 format_conversion const&   conversion,
                                 va_list&                   args)
{
    return convert_unsigned(os, conversion, args,
        [](io::output_stream& out, format_conversion const& conv, auto value)
        { return write_hex(out, conv, value); });
}

static size_t convert_pointer(io::output_stream&            os,
                              format_conversion const&      conversion,
                              va_list&                      args)
{
    uintptr_t const value = reinterpret_cast<uintptr_t>(va_arg(args, void*));
    return write_hex(os, conversion, value);
}

/**
 * Read a floating point argument, so that the following conversions read
 * their own arguments, then write the conversion text since floating point
 * conversion is not supported.
 */
static size_t convert_float(io::output_stream&          os,
                            format_conversion const&    conversion,
                            char const*                 format_spec,
                            va_list&                    args)
{
    if (conversion.length_modifier == format_conversion::length_modifier::L)
    {
        (void) va_arg(args, long double);
    }
    else
    {
        (void) va_arg(args, double);
    }

    return os.write(format_spec, conversion.format_length);
}

size_t writef(io::output_stream& os, char const *fmt, ...)
{
    va_list args;
    va_start(args, fmt);

    size_t const n_written = vwritef(os, fmt, args);

    va_end(args);
    return n_written;
}

size_t vwritef(io::output_stream& os, char const* fmt, va_list& args)
{
    size_t n_written = 0u;
    char const *fmt_iter = fmt;

    while (*fmt_iter != 0)
    {
        if (*fmt_iter == format_conversion::format_char)
        {
            size_t n_write = 0u;
            char const* const format_spec = fmt_iter;
            format_conversion conversion(fmt_iter);
            fmt_iter += conversion.format_length;

            // Read the '*' width and precision arguments, in that order,
            // before the conversion argument.
            if (conversion.width_state == format_conversion::modifier_state::use_asterisk)
            {
                int width = va_arg(args, int);
                if (width < 0)
                {
                    conversion.justification = format_conversion::justification::left;
                    width = -width;
                }
                conversion.width       = static_cast<short int>(width);
                conversion.width_state = format_conversion::modifier_state::is_specified;
            }

            if (conversion.precision_state == format_conversion::modifier_state::use_asterisk)
            {
                (void) va_arg(args, int);
            }

            if (conversion.parse_error != format_conversion::parse_error::none)
            {
                // Unknown conversion, or the format string ended within the
                // conversion: write it as is.
                n_written += os.write(format_spec, conversion.format_length);
                continue;
            }

            switch (conversion.conversion_specifier)
            {
            case format_conversion::format_char:
                n_write = os.write(&format_conversion::format_char,
                                   sizeof(format_conversion::format_char));
                break;

            case 'c':
                n_write = convert_char(os, args);
                break;

            case 's':
                n_write = convert_string(os, conversion, args);
                break;

            case 'd':
            case 'i':
                n_write = convert_int_to_dec(os, conversion, args);
                break;

            case 'o':       // For now octal will fall through to hex
            case 'x':
            case 'X':
                n_write = convert_int_to_hex(os, conversion, args);
                break;

            case 'u':
                n_write = convert_uint_to_dec(os, conversion, args);
                break;

            case 'f':
            case 'F':
            case 'e':
            case 'E':
            case 'a':
            case 'A':
            case 'g':
            case 'G':
                n_write = convert_float(os, conversion, format_spec, args);
                break;

            case 'p':
                n_write = convert_pointer(os, conversion, args);
                break;

            case 'n':
                // Read the pointer argument; nothing is stored through it.
                (void) va_arg(args, void*);
                break;

            default:
                break;
            }
            n_written += n_write;
        }
        else
        {
            n_written += os.write(fmt_iter, sizeof(*fmt_iter));
            fmt_iter += 1u;
        }
    }

    return n_written;
}
