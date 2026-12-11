/**
 * @file unit_tests/test_ltv_encode.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 *
 * Unit tests for BLE advertising Length/Type/Value (LTV) encoding.
 */

#include "gtest/gtest.h"
#include "ble/ltv_encode.h"

#include <vector>

namespace
{

std::vector<uint8_t> octets(ble::gap::advertising_data const& data)
{
    return std::vector<uint8_t>(data.data(), data.data() + data.size());
}

} // anonymous namespace

TEST(LtvEncode, DeviceAddressIsOctetsThenRandomFlag)
{
    std::array<uint8_t, 6u> const addr{0x11u, 0x22u, 0x33u, 0x44u, 0x55u, 0xc6u};
    using address_type = enum ble::gap::address::type;

    for (auto const type : {address_type::public_device,
                            address_type::random_static,
                            address_type::random_private_resolvable,
                            address_type::random_private_non_resolvable})
    {
        ble::gap::advertising_data data;
        EXPECT_EQ(ble::gap::ltv_encode_address(data, ble::gap::address(addr, type)), 9u);

        uint8_t const random_flag = (type == address_type::public_device) ? 0u : 1u;
        EXPECT_EQ(octets(data), (std::vector<uint8_t>{
            0x08u, 0x1bu, 0x11u, 0x22u, 0x33u, 0x44u, 0x55u, 0xc6u, random_flag}));
    }
}

TEST(LtvEncode, StringIsEncodedWithoutTerminator)
{
    ble::gap::advertising_data data;
    EXPECT_EQ(ble::gap::ltv_encode(data, ble::gap::type::local_name_complete, "abc"), 5u);
    EXPECT_EQ(octets(data), (std::vector<uint8_t>{0x04u, 0x09u, 'a', 'b', 'c'}));
}

TEST(LtvEncode, ElementThatDoesNotFitIsNotWritten)
{
    using address_type = enum ble::gap::address::type;
    ble::gap::advertising_data data;
    uint8_t const filler[26] = {};
    ASSERT_EQ(ble::gap::ltv_encode(data, ble::gap::type::manufacturer_specific_data,
                                   filler, std::size(filler)), 28u);

    // 3 octets remain: a 2 character string needs 4.
    EXPECT_EQ(ble::gap::ltv_encode(data, ble::gap::type::local_name_complete, "ab"), 0u);
    EXPECT_EQ(ble::gap::ltv_encode_address(
                  data, ble::gap::address({}, address_type::public_device)), 0u);
    EXPECT_EQ(data.size(), 28u);

    // A 1 character string fits exactly.
    EXPECT_EQ(ble::gap::ltv_encode(data, ble::gap::type::local_name_complete, "a"), 3u);
    EXPECT_EQ(data.size(), data.capacity());
}

TEST(LtvEncode, ValuesAreLittleEndian)
{
    ble::gap::advertising_data data;
    uint16_t const services[] = {0x180au, 0x180fu};
    EXPECT_EQ(ble::gap::ltv_encode(data, ble::gap::type::uuid_service_16_incomplete,
                                   services, std::size(services)), 6u);

    uint8_t const flags = 0x06u;
    EXPECT_EQ(ble::gap::ltv_encode(data, ble::gap::type::flags, flags), 3u);

    EXPECT_EQ(octets(data), (std::vector<uint8_t>{
        0x05u, 0x02u, 0x0au, 0x18u, 0x0fu, 0x18u, 0x02u, 0x01u, 0x06u}));
}
