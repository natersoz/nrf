/**
 * @file test_gap_address_table.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#include "gtest/gtest.h"
#include "ble/gap_address_table.h"

#include <array>
#include <cstdint>

using ble::gap::address;
using ble::gap::address_table;

namespace
{

/// A public device address whose octets are all 'value'.
address make_address(uint8_t                value,
                     enum address::type     type = address::type::public_device)
{
    std::array<uint8_t, address::octet_length> octets;
    octets.fill(value);
    return address(octets, type);
}

} // anonymous namespace

TEST(gap_address_table, starts_empty)
{
    address_table<4u> table;
    EXPECT_EQ(table.size(), 0u);
    EXPECT_EQ(table.capacity(), 4u);
    EXPECT_EQ(table.find(make_address(1u)), nullptr);
    EXPECT_EQ(table.begin(), table.end());
}

TEST(gap_address_table, insert_new_then_repeat)
{
    address_table<4u> table;
    address const addr = make_address(1u);

    EXPECT_TRUE(table.insert(addr, 10u));
    EXPECT_EQ(table.size(), 1u);

    EXPECT_FALSE(table.insert(addr, 20u));
    EXPECT_EQ(table.size(), 1u);

    auto const* node = table.find(addr);
    ASSERT_NE(node, nullptr);
    EXPECT_EQ(node->time, 20u);     // The time is the last seen time.
    EXPECT_EQ(node->address, addr);
}

TEST(gap_address_table, equality_ignores_time)
{
    address_table<4u> table;
    address const addr = make_address(1u);

    EXPECT_TRUE(table.insert(addr, 100u));
    EXPECT_FALSE(table.insert(addr, 0u));
    EXPECT_FALSE(table.insert(addr, UINT32_MAX));
    EXPECT_EQ(table.size(), 1u);
}

TEST(gap_address_table, type_is_part_of_equality)
{
    address_table<4u> table;

    // The same octets with different types.
    std::array<uint8_t, address::octet_length> octets;
    octets.fill(0xC1u);
    address const addr_public(octets, address::type::public_device);
    address const addr_static(octets, address::type::random_static);
    ASSERT_EQ(addr_public.octets, addr_static.octets);
    EXPECT_NE(addr_public, addr_static);

    EXPECT_TRUE(table.insert(addr_public, 1u));
    EXPECT_TRUE(table.insert(addr_static, 2u));
    EXPECT_EQ(table.size(), 2u);
}

TEST(gap_address_table, full_replaces_least_recently_seen)
{
    address_table<3u> table;
    EXPECT_TRUE(table.insert(make_address(1u), 10u));
    EXPECT_TRUE(table.insert(make_address(2u), 20u));
    EXPECT_TRUE(table.insert(make_address(3u), 30u));

    // Address 1 is seen again; address 2 is now the least recently seen.
    EXPECT_FALSE(table.insert(make_address(1u), 40u));

    EXPECT_TRUE(table.insert(make_address(4u), 50u));
    EXPECT_EQ(table.size(), 3u);
    EXPECT_EQ(table.find(make_address(2u)), nullptr);
    EXPECT_NE(table.find(make_address(1u)), nullptr);
    EXPECT_NE(table.find(make_address(3u)), nullptr);
    EXPECT_NE(table.find(make_address(4u)), nullptr);

    // Address 2 is new again.
    EXPECT_TRUE(table.insert(make_address(2u), 60u));
    EXPECT_EQ(table.find(make_address(3u)), nullptr);
}

TEST(gap_address_table, least_recent_across_time_wrap)
{
    address_table<2u, uint8_t> table;
    EXPECT_TRUE(table.insert(make_address(1u), 250u));  // Age at 10: 16
    EXPECT_TRUE(table.insert(make_address(2u), 4u));    // Age at 10:  6

    // The time wrapped from 255 to 0: address 1 is the least recently seen.
    EXPECT_TRUE(table.insert(make_address(3u), 10u));
    EXPECT_EQ(table.find(make_address(1u)), nullptr);
    EXPECT_NE(table.find(make_address(2u)), nullptr);
    EXPECT_NE(table.find(make_address(3u)), nullptr);
}

TEST(gap_address_table, clear)
{
    address_table<2u> table;
    EXPECT_TRUE(table.insert(make_address(1u), 1u));
    EXPECT_TRUE(table.insert(make_address(2u), 2u));

    table.clear();
    EXPECT_EQ(table.size(), 0u);
    EXPECT_EQ(table.find(make_address(1u)), nullptr);
    EXPECT_TRUE(table.insert(make_address(1u), 3u));
    EXPECT_EQ(table.size(), 1u);
}

TEST(gap_address_table, single_entry)
{
    address_table<1u> table;
    EXPECT_TRUE(table.insert(make_address(1u), 1u));
    EXPECT_TRUE(table.insert(make_address(2u), 2u));
    EXPECT_EQ(table.size(), 1u);
    EXPECT_EQ(table.find(make_address(1u)), nullptr);
    EXPECT_NE(table.find(make_address(2u)), nullptr);
}

TEST(gap_address, copy_and_equality)
{
    address const addr = make_address(1u, address::type::random_static);
    address copy;
    EXPECT_EQ(copy, make_address(0u));      // Default: all zeros, public.
    EXPECT_NE(copy, addr);

    copy = addr;
    EXPECT_EQ(copy, addr);
    EXPECT_EQ(address(addr), addr);
}

TEST(gap_address, octets_are_kept_as_given)
{
    std::array<uint8_t, address::octet_length> const octets = {
        0x11u, 0x22u, 0x33u, 0x44u, 0x55u, 0x26u };

    for (auto const type : { address::type::public_device,
                             address::type::random_static,
                             address::type::random_private_resolvable,
                             address::type::random_private_non_resolvable,
                             address::type::anonymous })
    {
        EXPECT_EQ(address(octets, type).octets, octets);
        EXPECT_EQ(address(octets.data(), static_cast<uint8_t>(type)).octets, octets);
    }
}

TEST(gap_address, is_valid)
{
    auto const with_msbyte = [](uint8_t msbyte, enum address::type type) {
        std::array<uint8_t, address::octet_length> octets = {
            0x11u, 0x22u, 0x33u, 0x44u, 0x55u, msbyte };
        return address(octets, type);
    };

    for (uint8_t const msbyte : { 0x00u, 0x3Fu, 0x40u, 0x7Fu, 0xC0u, 0xFFu })
    {
        EXPECT_TRUE(with_msbyte(msbyte, address::type::public_device).is_valid());
        EXPECT_FALSE(with_msbyte(msbyte, address::type::anonymous).is_valid());
    }

    EXPECT_TRUE (with_msbyte(0xC5u, address::type::random_static).is_valid());
    EXPECT_FALSE(with_msbyte(0x45u, address::type::random_static).is_valid());

    EXPECT_TRUE (with_msbyte(0x45u, address::type::random_private_resolvable).is_valid());
    EXPECT_FALSE(with_msbyte(0x05u, address::type::random_private_resolvable).is_valid());

    EXPECT_TRUE (with_msbyte(0x05u, address::type::random_private_non_resolvable).is_valid());
    EXPECT_FALSE(with_msbyte(0x85u, address::type::random_private_non_resolvable).is_valid());

    // A type value which is not one of the address types.
    std::array<uint8_t, address::octet_length> const octets{};
    EXPECT_FALSE(address(octets.data(), 0x10u).is_valid());
}

TEST(gap_address, to_chars_most_significant_octet_first)
{
    std::array<uint8_t, address::octet_length> const octets = {
        0x2eu, 0xaeu, 0xf6u, 0xd4u, 0x25u, 0xc7u };
    address const addr(octets, address::type::random_static);

    char buffer[address::chars_length];
    std::to_chars_result const result =
        addr.to_chars(std::begin(buffer), std::end(buffer));
    EXPECT_EQ(result.ec, std::errc{});
    EXPECT_STREQ(buffer, "c7:25:d4:f6:ae:2e");

    char short_buffer[address::chars_length - 1u];
    EXPECT_EQ(addr.to_chars(std::begin(short_buffer), std::end(short_buffer)).ec,
              std::errc::value_too_large);
}
