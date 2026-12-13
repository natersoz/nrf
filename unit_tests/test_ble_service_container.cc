/**
 * @file test_service_container.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "gtest/gtest.h"

#include "ble/gatt_service_container.h"
#include "ble/gatt_descriptors.h"
#include "ble/service/gap_service.h"
#include "ble/service/battery_service.h"
#include "ble/service/current_time_service.h"
#include "ble/gap_connection_parameters.h"

#include "ble/gatt_write_ostream.h"
#include "std_stream.h"
#include "null_stream.h"
#include "logger.h"

#include <iterator>
#include <type_traits>

static io::nullout_stream os;   // Change to io::stdout_stream for debug output

TEST(ServiceContainerTest, GAP_Battery_Time)
{
    logger& logger = logger::instance();
    logger.set_output_stream(os);
    logger.set_level(logger::level::info);

    // --- GAP service
    constexpr char   const device_name[]       = "periph";
    constexpr size_t const device_name_length  = std::size(device_name) - 1u;

    ble::gap::connection_parameters const gap_connection_parameters(
        ble::gap::connection_interval_msec(100),
        ble::gap::connection_interval_msec(200),
        0u,
        ble::gap::supervision_timeout_msec(4000u));

    ble::service::device_name   device_name_characteristic(device_name, device_name_length);
    ble::service::appearance    appearance_characteristic(ble::gatt::appearance::unknown);
    ble::service::ppcp          ppcp_characteristic(gap_connection_parameters);
    ble::service::gap_service   gap_service;

    gap_service.characteristic_add(device_name_characteristic);
    gap_service.characteristic_add(appearance_characteristic);
    gap_service.characteristic_add(ppcp_characteristic);

    // --- Battery Service
    ble::service::battery_level          battery_level_characteristic;
    ble::service::battery_power_state    battery_power_characteristic;
    ble::service::battery_service        battery_service;

    battery_service.characteristic_add(battery_level_characteristic);
    battery_service.characteristic_add(battery_power_characteristic);

    // --- Current Time Service
    ble::service::current_time_service  current_time_service;

    ble::gatt::service_container service_container;
    service_container.push_back(gap_service);
    service_container.push_back(battery_service);
    service_container.push_back(current_time_service);

    ble::gatt::service_container::discovery_iterator disco_iter = service_container.discovery_begin();
    auto const discovery_end = service_container.discovery_end();
    for (; disco_iter != discovery_end; ++disco_iter)
    {
        ble::gatt::service_container::discovery_iterator::iterator_node node = *disco_iter;
        ble::gatt::service_write(os, node.service);
        os.write("\n", 1u);
        ble::gatt::attribute_write(os, node.characteristic);
        os.write("\n", 1u);
    }
}


/**
 * Handle layout:
 *   0x0001          service A (no characteristics)
 *   0x0002          service B
 *   0x0003, 0x0004    characteristic B1 (decl, value)
 *   0x0005, 0x0006    characteristic B2 (decl, value)
 *   0x0007            CCCD of B2
 *   0x0008          service C
 *   0x0009, 0x000a    characteristic C1 (decl, value)
 */
class ServiceContainerHandlesTest: public ::testing::Test
{
protected:
    void SetUp() override
    {
        logger::instance().set_output_stream(os);

        service_a.decl.handle = 0x0001u;
        service_b.decl.handle = 0x0002u;
        service_c.decl.handle = 0x0008u;

        chr_b1.decl.handle = 0x0003u;  chr_b1.value_handle = 0x0004u;
        chr_b2.decl.handle = 0x0005u;  chr_b2.value_handle = 0x0006u;
        cccd_b2.decl.handle = 0x0007u;
        chr_c1.decl.handle = 0x0009u;  chr_c1.value_handle = 0x000au;

        service_b.characteristic_add(chr_b1);
        service_b.characteristic_add(chr_b2);
        chr_b2.descriptor_add(cccd_b2);
        service_c.characteristic_add(chr_c1);

        container.push_back(service_a);
        container.push_back(service_b);
        container.push_back(service_c);
    }

    void TearDown() override
    {
        container.clear();
    }

    static constexpr auto primary = ble::gatt::attribute_type::primary_service;
    static constexpr uint16_t props = ble::gatt::properties::read_write;

    ble::gatt::service        service_a{0x1800u, primary};
    ble::gatt::service        service_b{0x1801u, primary};
    ble::gatt::service        service_c{0x180fu, primary};
    ble::gatt::characteristic chr_b1{0x2a00u, props};
    ble::gatt::characteristic chr_b2{0x2a01u, props};
    ble::gatt::cccd           cccd_b2{chr_b2};
    ble::gatt::characteristic chr_c1{0x2a19u, props};

    ble::gatt::service_container container;
};

TEST_F(ServiceContainerHandlesTest, DiscoveryBeginSkipsEmptyServices)
{
    auto iter = container.discovery_begin();
    ASSERT_NE(iter, container.discovery_end());
    EXPECT_EQ(&(*iter).service,        &service_b);
    EXPECT_EQ(&(*iter).characteristic, &chr_b1);
}

TEST_F(ServiceContainerHandlesTest, DiscoveryBeginAllEmptyIsEnd)
{
    ble::gatt::service_container empty_container;
    ble::gatt::service           empty_service{0x1800u, primary};
    empty_container.push_back(empty_service);
    EXPECT_EQ(empty_container.discovery_begin(), empty_container.discovery_end());
    empty_container.clear();
}

TEST_F(ServiceContainerHandlesTest, CharacteristicHandleRanges)
{
    auto iter = container.discovery_begin();

    // B1 ends before B2's declaration.
    EXPECT_EQ(iter.handle_range(), ble::att::handle_range(0x0003u, 0x0004u));
    ++iter;

    // B2 ends at the end of service B, not past service C's declaration.
    EXPECT_EQ(iter.handle_range(), ble::att::handle_range(0x0005u, 0x0007u));
    ++iter;

    // C1 is the last characteristic of the last service.
    EXPECT_EQ(&(*iter).characteristic, &chr_c1);
    EXPECT_EQ(iter.handle_range(),
              ble::att::handle_range(0x0009u, ble::att::handle_maximum));
    ++iter;

    EXPECT_EQ(iter, container.discovery_end());
}

TEST_F(ServiceContainerHandlesTest, NextOpenCharacteristic)
{
    auto iter = container.next_open_characteristic(container.discovery_begin());
    ASSERT_NE(iter, container.discovery_end());
    EXPECT_EQ(&(*iter).characteristic, &chr_b2);

    ++iter;
    iter = container.next_open_characteristic(iter);
    ASSERT_NE(iter, container.discovery_end());
    EXPECT_EQ(&(*iter).characteristic, &chr_c1);

    ++iter;
    EXPECT_EQ(container.next_open_characteristic(iter), container.discovery_end());
}

TEST_F(ServiceContainerHandlesTest, FindByHandle)
{
    // Characteristic declaration and value handles.
    EXPECT_EQ(container.find_characteristic(uint16_t{0x0005u}), &chr_b2);
    EXPECT_EQ(container.find_characteristic(uint16_t{0x0006u}), &chr_b2);

    // A descriptor handle is not a characteristic.
    EXPECT_EQ(container.find_characteristic(uint16_t{0x0007u}), nullptr);
    EXPECT_EQ(container.find_attribute(uint16_t{0x0007u}),
              static_cast<ble::gatt::attribute*>(&cccd_b2));

    // A characteristic value handle resolves to the characteristic.
    EXPECT_EQ(container.find_attribute(uint16_t{0x000au}),
              static_cast<ble::gatt::attribute*>(&chr_c1));

    EXPECT_EQ(container.find_attribute(uint16_t{0x0010u}), nullptr);
}

/// A characteristic whose handles are not yet assigned is not found by
/// handle_invalid.
TEST_F(ServiceContainerHandlesTest, FindCharacteristicInvalidHandle)
{
    ble::gatt::characteristic chr_unassigned{0x2a1au, props};
    service_c.characteristic_add(chr_unassigned);

    EXPECT_EQ(container.find_characteristic(ble::att::handle_invalid), nullptr);
    EXPECT_EQ(container.find_attribute(ble::att::handle_invalid), nullptr);

    service_c.characteristic_list.erase(
        service_c.characteristic_list.iterator_to(chr_unassigned));
}

static_assert(std::is_same_v<
    std::iterator_traits<ble::gatt::service_container::discovery_iterator>::difference_type,
    std::ptrdiff_t>);

TEST_F(ServiceContainerHandlesTest, DecrementSkipsEmptyServices)
{
    // Add an empty service at the end; decrement from end() must skip it.
    ble::gatt::service service_d{0x1810u, primary};
    service_d.decl.handle = 0x000bu;
    container.push_back(service_d);

    auto iter = container.discovery_end();
    --iter;
    EXPECT_EQ(&iter->characteristic, &chr_c1);
    --iter;
    EXPECT_EQ(&iter->characteristic, &chr_b2);
    --iter;
    EXPECT_EQ(&iter->characteristic, &chr_b1);
    EXPECT_EQ(iter, container.discovery_begin());

    // Insert an empty service between B and C; decrement must skip it.
    // Iteration does not depend on handles so none is assigned.
    ble::gatt::service service_e{0x1811u, primary};
    container.insert(container.iterator_to(service_c), service_e);

    iter = container.discovery_begin();
    ++iter;
    ++iter;
    EXPECT_EQ(&iter->characteristic, &chr_c1);
    --iter;
    EXPECT_EQ(&iter->characteristic, &chr_b2);

    container.erase(container.iterator_to(service_e));
    container.erase(container.iterator_to(service_d));
}

TEST_F(ServiceContainerHandlesTest, ServiceHandleRange)
{
    EXPECT_EQ(container.service_handle_range(service_a),
              ble::att::handle_range(0x0001u, 0x0001u));
    EXPECT_EQ(container.service_handle_range(service_b),
              ble::att::handle_range(0x0002u, 0x0007u));
    EXPECT_EQ(container.service_handle_range(service_c),
              ble::att::handle_range(0x0008u, ble::att::handle_maximum));

    // A following service whose handle is unassigned must not cause the
    // range end to wrap to 0xffff - 1 nor truncate the range.
    ble::gatt::service service_unassigned{0x1812u, primary};
    container.push_back(service_unassigned);
    EXPECT_EQ(container.service_handle_range(service_c),
              ble::att::handle_range(0x0008u, ble::att::handle_maximum));
    container.erase(container.iterator_to(service_unassigned));
}

TEST_F(ServiceContainerHandlesTest, ServiceHandleRangeUnsorted)
{
    // Container order does not match handle order.
    container.clear();
    container.push_back(service_c);
    container.push_back(service_a);
    container.push_back(service_b);

    EXPECT_EQ(container.service_handle_range(service_b),
              ble::att::handle_range(0x0002u, 0x0007u));
    EXPECT_EQ(container.find_service_by_handle(0x0007u), &service_b);
    EXPECT_EQ(container.find_service_by_handle(0x0009u), &service_c);
    EXPECT_EQ(container.find_service_by_handle(0x0001u), &service_a);
    EXPECT_EQ(container.find_service_by_handle(0x0000u), nullptr);
}

TEST_F(ServiceContainerHandlesTest, IteratorsFromDifferentContainersDiffer)
{
    ble::gatt::service_container other;
    EXPECT_NE(other.discovery_end(), container.discovery_end());
    EXPECT_EQ(ble::gatt::service_container::discovery_iterator(),
              ble::gatt::service_container::discovery_iterator());
}

TEST_F(ServiceContainerHandlesTest, ServiceEndHandleBoundsLookups)
{
    // Service B actually ends at 0x0005; handles 0x0006, 0x0007 belong to
    // a service which is not in the container.
    service_b.end_handle = 0x0005u;
    chr_b2.descriptor_list.clear();

    EXPECT_EQ(container.service_handle_range(service_b),
              ble::att::handle_range(0x0002u, 0x0005u));
    EXPECT_EQ(container.find_service_by_handle(0x0005u), &service_b);
    EXPECT_EQ(container.find_service_by_handle(0x0006u), nullptr);
    EXPECT_EQ(container.find_service_by_handle(0x0007u), nullptr);
    EXPECT_EQ(container.find_service_by_handle(0x0008u), &service_c);

    // The last characteristic of service B ends with the service.
    auto iter = container.discovery_begin();
    ++iter;
    EXPECT_EQ(&iter->characteristic, &chr_b2);
    EXPECT_EQ(iter.handle_range(), ble::att::handle_range(0x0005u, 0x0005u));

    service_b.end_handle = ble::att::handle_invalid;
}

TEST_F(ServiceContainerHandlesTest, IncrementSkipsConsecutiveEmptyServices)
{
    // Empty services between B and C, and at the end of the container.
    ble::gatt::service empty_1{0x1810u, primary};
    ble::gatt::service empty_2{0x1811u, primary};
    ble::gatt::service empty_3{0x1812u, primary};
    ble::gatt::service empty_4{0x1813u, primary};
    container.insert(container.iterator_to(service_c), empty_1);
    container.insert(container.iterator_to(service_c), empty_2);
    container.push_back(empty_3);
    container.push_back(empty_4);

    auto iter = container.discovery_begin();
    EXPECT_EQ(&iter->characteristic, &chr_b1);
    EXPECT_EQ(&(iter++)->characteristic, &chr_b1);
    EXPECT_EQ(&iter->characteristic, &chr_b2);
    EXPECT_EQ(&iter->service,        &service_b);
    ++iter;
    EXPECT_EQ(&iter->characteristic, &chr_c1);
    EXPECT_EQ(&iter->service,        &service_c);
    ++iter;
    EXPECT_EQ(iter, container.discovery_end());

    EXPECT_EQ(std::distance(container.discovery_begin(),
                            container.discovery_end()), 3);

    for (ble::gatt::service* service : {&empty_1, &empty_2, &empty_3, &empty_4})
    {
        container.erase(container.iterator_to(*service));
    }
}

TEST_F(ServiceContainerHandlesTest, HandleRangeNextCharacteristicUnassigned)
{
    // The next characteristic in the service has no handle assigned; the range
    // end must not wrap. It ends with the service.
    chr_b2.decl.handle = ble::att::handle_invalid;
    EXPECT_EQ(container.discovery_begin().handle_range(),
              ble::att::handle_range(0x0003u, 0x0007u));

    // An unassigned characteristic between assigned ones is ignored.
    ble::gatt::characteristic chr_unassigned{0x2a05u, props};
    chr_b2.decl.handle = 0x0005u;
    service_b.characteristic_list.insert(
        service_b.characteristic_list.iterator_to(chr_b2), chr_unassigned);
    EXPECT_EQ(container.discovery_begin().handle_range(),
              ble::att::handle_range(0x0003u, 0x0004u));
}

TEST_F(ServiceContainerHandlesTest, HandleRangeUnassignedIsInvalid)
{
    // Before handles are assigned there is no range, and nothing is 'open'.
    for (ble::gatt::characteristic* chr : {&chr_b1, &chr_b2, &chr_c1})
    {
        chr->decl.handle = ble::att::handle_invalid;
    }

    ble::att::handle_range const invalid(ble::att::handle_invalid,
                                         ble::att::handle_invalid);
    for (auto iter = container.discovery_begin();
         iter != container.discovery_end(); ++iter)
    {
        EXPECT_EQ(iter.handle_range(), invalid);
    }
    EXPECT_EQ(container.next_open_characteristic(container.discovery_begin()),
              container.discovery_end());
}

TEST_F(ServiceContainerHandlesTest, HandleRangeAtEndIsInvalid)
{
    EXPECT_EQ(container.discovery_end().handle_range(),
              ble::att::handle_range(ble::att::handle_invalid,
                                     ble::att::handle_invalid));
}
