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

namespace
{

/// The (type, data length) of each LTV object the iterator yields.
std::vector<std::pair<uint8_t, std::size_t>> parse(std::vector<uint8_t> const& raw)
{
    ble::gap::advertising_data const data(raw.data(),
                                          static_cast<ble::att::length_t>(raw.size()));
    std::vector<std::pair<uint8_t, std::size_t>> objects;
    for (auto iter = data.begin(); iter != data.end(); ++iter)
    {
        ble::gap::ltv_data const ltv = *iter;
        // Every object lies within the data received.
        EXPECT_LE(ltv.end(), data.end_pointer());
        objects.emplace_back(static_cast<uint8_t>(ltv.type()), ltv.length() - 1u);
    }
    return objects;
}

using objects = std::vector<std::pair<uint8_t, std::size_t>>;

} // anonymous namespace

TEST(AdvertisingData, IteratesWellFormedData)
{
    EXPECT_EQ(parse({0x02, 0x01, 0x06,  0x04, 0x09, 'a', 'b', 'c',  0x01, 0xFF}),
              (objects{{0x01, 1u}, {0x09, 3u}, {0xFF, 0u}}));
    EXPECT_EQ(parse({}), objects{});
}

TEST(AdvertisingData, StopsAtMalformedData)
{
    // The last object claims more data than was received.
    EXPECT_EQ(parse({0x02, 0x01, 0x06,  0x09, 0x09, 'p', 'e'}),
              (objects{{0x01, 1u}}));

    // A length octet with no type octet after it.
    EXPECT_EQ(parse({0x02, 0x01, 0x06,  0x05}), (objects{{0x01, 1u}}));

    // A length of 0 ends the significant data.
    EXPECT_EQ(parse({0x02, 0x01, 0x06,  0x00,  0x02, 0x01, 0x06}),
              (objects{{0x01, 1u}}));

    // A first object longer than the whole buffer.
    EXPECT_EQ(parse({0xFF, 0x09, 'x'}), objects{});
}

TEST(AdvertisingData, ReceivedDataIsLimitedToMaxLength)
{
    std::vector<uint8_t> raw(40u, 0x00u);
    raw[0] = 0x1E;                      // 30: fills the 31 octets exactly.
    raw[1] = 0xFF;
    ble::gap::advertising_data const data(raw.data(), 40u);
    EXPECT_EQ(data.size(), ble::gap::advertising_data::max_length);
    EXPECT_EQ(parse(raw), (objects{{0xFF, 29u}}));
}

TEST(AdvertisingData, PushBackLtvCopiesTheWholeObject)
{
    uint8_t const raw[] = {0x04, 0x09, 'a', 'b', 'c'};
    ble::gap::advertising_data data;
    data.push_back(ble::gap::ltv_data(raw));
    EXPECT_EQ(octets(data), (std::vector<uint8_t>(std::begin(raw), std::end(raw))));
}

TEST(LtvEncode, NullStringEncodesNothing)
{
    ble::gap::advertising_data data;
    EXPECT_EQ(ble::gap::ltv_encode(data, ble::gap::type::local_name_complete,
                                   static_cast<char const*>(nullptr)), 0u);
    EXPECT_EQ(data.size(), 0u);
}
