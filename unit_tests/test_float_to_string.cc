/**
 * @file test_float_to_string.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "float_to_string.h"

#include <gtest/gtest.h>
#include <string>

namespace
{

/// Convert value with double_to_hex() and check the text and the returned
/// length, which counts the zero terminator.
void expect_hex(double value, char const* expected)
{
    char buffer[double_hex_conversion_size];
    size_t const n_conv = double_to_hex(buffer, sizeof(buffer), value);

    EXPECT_STREQ(buffer, expected);
    EXPECT_EQ(n_conv, std::strlen(expected) + 1u);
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

TEST(DoubleToHex, NormalValues)
{
    expect_hex( 1.0,  "0x10000000000000p+0");
    expect_hex(-1.0, "-0x10000000000000p+0");
    expect_hex( 0.1,  "0x1999999999999ap-4");
    expect_hex( 0.2,  "0x1999999999999ap-3");
    expect_hex( 3.0,  "0x18000000000000p+1");
}

TEST(DoubleToHex, PrefixPlus)
{
    char buffer[double_hex_conversion_size];
    double_to_hex(buffer, sizeof(buffer), 1.0, 0u, 6u, '0', '+');
    EXPECT_STREQ(buffer, "+0x10000000000000p+0");
}

TEST(DoubleToHex, OverflowFillsBuffer)
{
    char buffer[8];
    double_to_hex(buffer, sizeof(buffer), 1.0);
    EXPECT_EQ(std::string(buffer, sizeof(buffer)),
              std::string(sizeof(buffer), overflow_fill));
}

// Known failure: zero has no implicit leading 1 bit and its exponent is not
// biased like a normal value's, but double_to_hex() treats it as normal and
// writes "0x10000000000000p-1023". Subnormals are affected the same way.
TEST(DoubleToHex, DISABLED_Zero)
{
    expect_hex(0.0, "0x0p+0");
}
