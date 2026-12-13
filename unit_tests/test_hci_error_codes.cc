/**
 * @file test_hci_error_codes.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#include "gtest/gtest.h"
#include "ble/hci_error_codes.h"

using ble::hci::error_code;
using ble::hci::to_string;

TEST(HciErrorCodes, ToString)
{
    EXPECT_STREQ(to_string(error_code::success), "success");
    EXPECT_STREQ(to_string(error_code::remote_user_terminated_connection),
                 "remote_user_terminated_connection");
    EXPECT_STREQ(to_string(error_code::connection_terminated_by_local_host),
                 "connection_terminated_by_local_host");
    EXPECT_STREQ(to_string(error_code::insufficient_channels),
                 "insufficient_channels");
}

TEST(HciErrorCodes, ReservedAndUndefined)
{
    EXPECT_STREQ(to_string(error_code::reserved_for_future_use_0x2B), "reserved");
    EXPECT_STREQ(to_string(static_cast<error_code>(0x49)), "reserved");
    EXPECT_STREQ(to_string(static_cast<error_code>(0xFF)), "reserved");
}

TEST(HciErrorCodes, EveryDefinedCodeHasAName)
{
    for (unsigned int value = 0x00u; value <= 0x48u; ++value)
    {
        if ((value == 0x2Bu) or (value == 0x31u) or (value == 0x33u))
        {
            continue;
        }

        EXPECT_STRNE(to_string(static_cast<error_code>(value)), "reserved")
            << "value: 0x" << std::hex << value;
    }
}
