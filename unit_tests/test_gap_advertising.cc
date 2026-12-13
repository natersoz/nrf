/**
 * @file test_gap_advertising.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#include "gtest/gtest.h"
#include "ble/gap_advertising.h"

#include <cstdint>

using ble::gap::advertising;

TEST(GapAdvertising, IntervalMsec)
{
    EXPECT_EQ(advertising::interval_msec(100u),   160u);
    EXPECT_EQ(advertising::interval_msec(20u),    advertising::interval_minimum);

    // Below the minimum 20 msec.
    EXPECT_EQ(advertising::interval_msec(0u),     advertising::interval_minimum);
    EXPECT_EQ(advertising::interval_msec(10u),    advertising::interval_minimum);

    // At and beyond the maximum 10.24 sec, including values whose conversion
    // would overflow 32 bits.
    EXPECT_EQ(advertising::interval_msec(10240u),     advertising::interval_maximum);
    EXPECT_EQ(advertising::interval_msec(20000u),     advertising::interval_maximum);
    EXPECT_EQ(advertising::interval_msec(UINT32_MAX), advertising::interval_maximum);
}
