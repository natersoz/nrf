/**
 * @file test_float_to_string.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "float_to_string.h"

#include <gtest/gtest.h>
#include <cfloat>
#include <cmath>
#include <limits>
#include <string>

namespace
{

/// Convert value with double_to_hex() and check the text and the returned
/// length, which does not count the zero terminator.
void expect_hex(double value, char const* expected)
{
    char buffer[double_hex_conversion_size];
    size_t const n_conv = double_to_hex(buffer, sizeof(buffer), value);

    EXPECT_STREQ(buffer, expected);
    EXPECT_EQ(n_conv, std::strlen(expected));
}

} // anonymous namespace

TEST(DoubleExtractParts, One)
{
    double_parts const parts = double_extract_parts(1.0);
    EXPECT_EQ(parts.sign,     0u);
    EXPECT_EQ(parts.exponent, 0x3ffu);
    EXPECT_EQ(parts.mantissa, 0x10000000000000ull);
}

TEST(DoubleExtractParts, NegativeTenth)
{
    double_parts const parts = double_extract_parts(-0.1);
    EXPECT_EQ(parts.sign,     1u);
    EXPECT_EQ(parts.exponent, 0x3fbu);
    EXPECT_EQ(parts.mantissa, 0x1999999999999aull);
}

TEST(DoubleExtractParts, ZeroHasNoImplicitBit)
{
    double_parts const parts = double_extract_parts(0.0);
    EXPECT_EQ(parts.sign,     0u);
    EXPECT_EQ(parts.exponent, 0u);
    EXPECT_EQ(parts.mantissa, 0u);
}

TEST(DoubleExtractParts, InfinityHasNoImplicitBit)
{
    double_parts const parts =
        double_extract_parts(std::numeric_limits<double>::infinity());
    EXPECT_EQ(parts.exponent, double_exponent_max);
    EXPECT_EQ(parts.mantissa, 0u);
}

TEST(DoubleToHex, NormalValues)
{
    expect_hex( 1.0,  "0x10000000000000p+0");
    expect_hex(-1.0, "-0x10000000000000p+0");
    expect_hex( 0.5,  "0x10000000000000p-1");
    expect_hex( 0.1,  "0x1999999999999ap-4");
    expect_hex( 0.2,  "0x1999999999999ap-3");
    expect_hex( 3.0,  "0x18000000000000p+1");
    expect_hex(DBL_MIN, "0x10000000000000p-1022");
    expect_hex(DBL_MAX, "0x1fffffffffffffp+1023");
}

TEST(DoubleToHex, Zero)
{
    expect_hex( 0.0,  "0x00000000000000p+0");
    expect_hex(-0.0, "-0x00000000000000p+0");
}

TEST(DoubleToHex, Subnormal)
{
    double const smallest = std::numeric_limits<double>::denorm_min();
    double const largest  = std::nextafter(DBL_MIN, 0.0);

    expect_hex( smallest,  "0x00000000000001p-1022");
    expect_hex(-smallest, "-0x00000000000001p-1022");
    expect_hex( largest,   "0x0fffffffffffffp-1022");
}

TEST(DoubleToHex, InfinityAndNan)
{
    double const inf = std::numeric_limits<double>::infinity();
    expect_hex( inf,  "inf");
    expect_hex(-inf, "-inf");
    expect_hex(std::numeric_limits<double>::quiet_NaN(), "nan");
}

TEST(DoubleToHex, PrefixPlus)
{
    char buffer[double_hex_conversion_size];
    double_to_hex(buffer, sizeof(buffer), 1.0, 0u, 6u, '0', '+');
    EXPECT_STREQ(buffer, "+0x10000000000000p+0");
}

TEST(DoubleToHex, ExactFit)
{
    char buffer[sizeof("0x10000000000000p+0")];
    EXPECT_EQ(double_to_hex(buffer, sizeof(buffer), 1.0), sizeof(buffer) - 1u);
    EXPECT_STREQ(buffer, "0x10000000000000p+0");
}

TEST(DoubleToHex, OverflowFillsBuffer)
{
    char buffer[sizeof("0x10000000000000p+0") - 1u];
    size_t const n_conv = double_to_hex(buffer, sizeof(buffer), 1.0);

    EXPECT_EQ(n_conv, sizeof(buffer) - 1u);
    EXPECT_EQ(std::string(buffer), std::string(sizeof(buffer) - 1u, overflow_fill));
}

TEST(DoubleToHex, ZeroLengthWritesNothing)
{
    char buffer[1] = {'x'};
    EXPECT_EQ(double_to_hex(buffer, 0u, 1.0), 0u);
    EXPECT_EQ(buffer[0], 'x');
}
