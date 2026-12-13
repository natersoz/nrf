/**
 * @file test_gap_scan_parameters.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#include "gtest/gtest.h"
#include "ble/gap_scan_parameters.h"

using ble::gap::scan_parameters;

TEST(GapScanParameters, IntervalMsec)
{
    EXPECT_EQ(scan_parameters::interval_msec(40u), 64u);
    EXPECT_EQ(scan_parameters::interval_msec(30u), 48u);

    // Below the minimum.
    EXPECT_EQ(scan_parameters::interval_msec(0u), scan_parameters::interval_minimum);
    EXPECT_EQ(scan_parameters::interval_msec(1u), scan_parameters::interval_minimum);

    // At and beyond the maximum, including values whose conversion to
    // 0.625 msec units would overflow 32 bits.
    EXPECT_EQ(scan_parameters::interval_msec(40959u), 0xFFFEu);
    EXPECT_EQ(scan_parameters::interval_msec(41000u), 0xFFFEu);
    EXPECT_EQ(scan_parameters::interval_msec(5000000u), 0xFFFEu);
    EXPECT_EQ(scan_parameters::interval_msec(UINT32_MAX), 0xFFFEu);
}

TEST(GapScanParameters, Defaults)
{
    scan_parameters const params;
    EXPECT_EQ(params.interval, 64u);
    EXPECT_EQ(params.window,   48u);
}

TEST(GapScanParameters, LimitsIntervalAndWindow)
{
    scan_parameters const in_range(100u, 50u);
    EXPECT_EQ(in_range.interval, 100u);
    EXPECT_EQ(in_range.window,    50u);

    scan_parameters const window_too_long(100u, 200u);
    EXPECT_EQ(window_too_long.interval, 100u);
    EXPECT_EQ(window_too_long.window,   100u);

    scan_parameters const too_short(1u, 0u);
    EXPECT_EQ(too_short.interval, scan_parameters::interval_minimum);
    EXPECT_EQ(too_short.window,   scan_parameters::window_minimum);
}
