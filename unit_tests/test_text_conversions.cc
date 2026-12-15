/**
 * @file test_text_conversions.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 *
 * Edge cases of the integer to text conversions, vwritef(), write_data(),
 * the byte array to_chars() and the gregorian calendar.
 */

#include "gtest/gtest.h"
#include "array_u8_to_chars.h"
#include "buffer_stream.h"
#include "gregorian.h"
#include "int_to_string.h"
#include "vwritef.h"
#include "write_data.h"

#include <array>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace
{
std::string format(char const* fmt, ...)
{
    io::buffer_stream os;
    va_list args;
    va_start(args, fmt);
    vwritef(os, fmt, args);
    va_end(args);
    return os.text;
}
} // anonymous namespace

// A width as large as the buffer must not write before the buffer.
TEST(TextConversions, DecimalWidthStaysInBuffer)
{
    struct
    {
        char guard[4u];
        char buffer[dec_conversion_size<int>];
    } conv;
    std::memset(conv.guard, 'G', sizeof(conv.guard));

    size_t const n_conv = int_to_dec(conv.buffer, sizeof(conv.buffer), 5,
                                     sizeof(conv.buffer) + 10u, ' ');

    EXPECT_EQ(std::string(conv.guard, sizeof(conv.guard)), "GGGG");
    EXPECT_EQ(n_conv, sizeof(conv.buffer) - 1u);
    EXPECT_EQ(std::strlen(conv.buffer), n_conv);
    EXPECT_EQ(conv.buffer[n_conv - 1u], '5');
}

TEST(TextConversions, DecimalMinimumValues)
{
    EXPECT_EQ(format("%d", INT_MIN), "-2147483648");
    EXPECT_EQ(format("%lld", LLONG_MIN), "-9223372036854775808");
    EXPECT_EQ(format("%jd", INTMAX_MIN), "-9223372036854775808");
    EXPECT_EQ(format("%llu", ULLONG_MAX), "18446744073709551615");
}

TEST(TextConversions, DecimalPadding)
{
    EXPECT_EQ(format("%5d|", -42), "  -42|");
    EXPECT_EQ(format("%05d|", -42), "-0042|");
    EXPECT_EQ(format("%+d|", 42), "+42|");
    EXPECT_EQ(format("%-6d|", 42), "42    |");
    EXPECT_EQ(format("%-6u|", 42u), "42    |");
}

TEST(TextConversions, HexPaddingAndLength)
{
    EXPECT_EQ(format("%8x|", 0xabu), "      ab|");
    EXPECT_EQ(format("%08x|", 0xabu), "000000ab|");
    EXPECT_EQ(format("%-4x|", 0xabu), "ab  |");
    EXPECT_EQ(format("%x|", 0u), "0|");
    EXPECT_EQ(format("%hhx|", -1), "ff|");
    EXPECT_EQ(format("%hx|", -1), "ffff|");
    EXPECT_EQ(format("%llx|", 0x123456789abcdefull), "123456789abcdef|");
}

TEST(TextConversions, AsteriskWidthAndPrecision)
{
    EXPECT_EQ(format("%*d|%d", 5, 42, 7), "   42|7");
    EXPECT_EQ(format("%*d|", -5, 42), "42   |");
    EXPECT_EQ(format("%.*d|%d", 3, 42, 7), "42|7");
}

// Unsupported conversions read their argument so later ones stay aligned.
TEST(TextConversions, UnsupportedConversionsKeepArguments)
{
    EXPECT_EQ(format("%f then %u", 1.5, 9u), "%f then 9");
    EXPECT_EQ(format("%5.2e then %s", 1.5, "abc"), "%5.2e then abc");
    int count = 0;
    EXPECT_EQ(format("%n%u", &count, 9u), "9");
    EXPECT_EQ(count, 0);
}

TEST(TextConversions, FormatEndsWithPercent)
{
    char const fmt[] = "100%";
    EXPECT_EQ(format(fmt), "100%");
    EXPECT_EQ(format("%"), "%");
    EXPECT_EQ(format("%5"), "%5");
}

TEST(TextConversions, Strings)
{
    char const* const null_string = nullptr;
    EXPECT_EQ(format("%s", null_string), "(null)");
    EXPECT_EQ(format("%5s|", "ab"), "   ab|");
    EXPECT_EQ(format("%-5s|", "ab"), "ab   |");
    EXPECT_EQ(format("%zu %c", sizeof(int), 'x'), std::to_string(sizeof(int)) + " x");
}

// Each line of an address prefixed dump starts 16 bytes after the previous.
TEST(TextConversions, WriteDataAddressPrefix)
{
    uint8_t data[40u];
    for (size_t index = 0u; index < sizeof(data); ++index)
    {
        data[index] = static_cast<uint8_t>(index);
    }

    io::buffer_stream os;
    io::write_data(os, data, sizeof(data), false, io::data_prefix::address);

    size_t line_start = 0u;
    for (size_t line = 0u; line < 3u; ++line)
    {
        char expected[32u];
        std::snprintf(expected, sizeof(expected), "%0*llx: ",
                      static_cast<int>(sizeof(uintptr_t) * 2u),
                      static_cast<unsigned long long>(
                          reinterpret_cast<uintptr_t>(data) + line * 16u));
        EXPECT_EQ(os.text.compare(line_start, std::strlen(expected), expected), 0)
            << os.text;
        line_start = os.text.find('\n', line_start) + 1u;
    }
}

TEST(TextConversions, WriteDataIndexPrefix)
{
    uint8_t const data[20u] = {};
    io::buffer_stream os;
    io::write_data(os, data, sizeof(data), false, io::data_prefix::index);

    std::string const index_1 = std::string(sizeof(size_t) * 2u - 2u, '0') + "10: ";
    EXPECT_NE(os.text.find("\n" + index_1), std::string::npos) << os.text;
}

TEST(TextConversions, ByteArrayToChars)
{
    std::array<uint8_t, 3u> const data = {{ 0x01, 0xab, 0xff }};

    char with_separator[utility::array_uint8_conversion_size<3u>];
    utility::to_chars(data, std::begin(with_separator), std::end(with_separator));
    EXPECT_STREQ(with_separator, "01:ab:ff");

    char no_separator[utility::array_uint8_conversion_size<3u, 0>];
    utility::to_chars<3u, 0>(data, std::begin(no_separator), std::end(no_separator));
    EXPECT_STREQ(no_separator, "01abff");

    std::array<uint8_t, 0u> const empty = {};
    char empty_chars[utility::array_uint8_conversion_size<0u>];
    utility::to_chars(empty, std::begin(empty_chars), std::end(empty_chars));
    EXPECT_STREQ(empty_chars, "");
}

TEST(TextConversions, GregorianMonthLengths)
{
    using utility::gregorian;
    unsigned const days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    for (uint8_t month = 1u; month <= 12u; ++month)
    {
        EXPECT_EQ(gregorian::days_in_month(month, 2023u), days[month - 1u])
            << "month " << unsigned(month);
    }
    EXPECT_EQ(gregorian::days_in_month(gregorian::February, 2024u), 29u);

    EXPECT_TRUE (gregorian::is_valid(gregorian(2024u, 3u, 31u)));
    EXPECT_FALSE(gregorian::is_valid(gregorian(2024u, 9u, 31u)));
}

TEST(TextConversions, GregorianDayOfWeek)
{
    using utility::gregorian;
    EXPECT_EQ(gregorian::calc_day_of_week(gregorian(1601u, 1u, 1u)), gregorian::monday);
    EXPECT_EQ(gregorian::calc_day_of_week(gregorian(2000u, 1u, 1u)), gregorian::saturday);
    EXPECT_EQ(gregorian::calc_day_of_week(gregorian(2024u, 4u, 1u)), gregorian::monday);
    EXPECT_EQ(gregorian::calc_day_of_week(gregorian(2026u, 12u, 13u)), gregorian::sunday);
    EXPECT_EQ(gregorian::calc_day_of_week(gregorian(2026u, 12u, 15u)), gregorian::tuesday);
}

// 2024-03-31 is day 91 of a leap year; it converts from seconds and back.
TEST(TextConversions, GregorianFromSeconds)
{
    using utility::gregorian;
    gregorian const date(2024u, 3u, 31u, 12u, 34u, 56u);
    gregorian const converted(gregorian::seconds_since_epoch(date));

    EXPECT_EQ(converted.year,         2024u);
    EXPECT_EQ(converted.month,        3u);
    EXPECT_EQ(converted.day_of_month, 31u);
    EXPECT_EQ(converted.hours,        12u);
    EXPECT_EQ(converted.minutes,      34u);
    EXPECT_EQ(converted.seconds,      56u);
}
