/**
 * @file test_gap_connection_parameters.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#include "gtest/gtest.h"
#include "ble/gap_connection_parameters.h"

#include <cstdint>

using namespace ble::gap;

TEST(GapConnectionParameters, ConnectionIntervalMsec)
{
    EXPECT_EQ(connection_interval_msec(100u), 80u);
    EXPECT_EQ(connection_interval_msec(200u), 160u);
    EXPECT_EQ(connection_interval_msec(8u),     6u);    // 7.5 msec, rounded down

    // Below the minimum 7.5 msec.
    EXPECT_EQ(connection_interval_msec(0u), connection_interval_minimum);
    EXPECT_EQ(connection_interval_msec(5u), connection_interval_minimum);

    // At and beyond the maximum 4 sec, including values whose conversion
    // would overflow 32 bits.
    EXPECT_EQ(connection_interval_msec(4000u),       connection_interval_maximum);
    EXPECT_EQ(connection_interval_msec(5000u),       connection_interval_maximum);
    EXPECT_EQ(connection_interval_msec(UINT32_MAX),  connection_interval_maximum);
}

TEST(GapConnectionParameters, SupervisionTimeoutMsec)
{
    EXPECT_EQ(supervision_timeout_msec(4000u), 400u);

    // Below the minimum 100 msec and above the maximum 32 sec.
    EXPECT_EQ(supervision_timeout_msec(0u),         supervision_timeout_minimum);
    EXPECT_EQ(supervision_timeout_msec(50u),        supervision_timeout_minimum);
    EXPECT_EQ(supervision_timeout_msec(32000u),     supervision_timeout_maximum);
    EXPECT_EQ(supervision_timeout_msec(40000u),     supervision_timeout_maximum);
    EXPECT_EQ(supervision_timeout_msec(UINT32_MAX), supervision_timeout_maximum);
}
