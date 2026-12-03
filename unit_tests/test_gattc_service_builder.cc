/**
 * @file test_gattc_service_builder.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Drive ble::gattc::service_builder with a fake set of discovery operations,
 * feeding it the responses a GATT server would produce.
 */

#include "gtest/gtest.h"

#include "ble/gattc_service_builder.h"
#include "ble/gatt_service_container.h"
#include "ble/gatt_descriptors.h"

#include "null_stream.h"
#include "logger.h"

#include <boost/uuid/string_generator.hpp>

#include <array>
#include <functional>
#include <system_error>
#include <vector>

static io::nullout_stream os;

namespace
{

enum class request_type { services, characteristics, descriptors, attributes };

struct request
{
    request_type    type;
    uint16_t        first;
    uint16_t        last;

    bool operator==(request const& other) const {
        return (type == other.type) and (first == other.first) and (last == other.last);
    }
};

std::ostream& operator<<(std::ostream& out, request const& req)
{
    return out << "{" << static_cast<int>(req.type) << ", 0x" << std::hex
               << req.first << ", 0x" << req.last << std::dec << "}";
}

/// Records each discovery request; optionally fails a request type.
struct fake_discovery_operations: public ble::gattc::discovery_operations
{
    std::vector<request>    requests;
    bool                    fail_services        = false;
    bool                    fail_characteristics = false;
    bool                    fail_descriptors     = false;

    /// Called from within discover_primary_services(), before it returns;
    /// simulates a response delivered in ISR context.
    std::function<void()>   on_primary_services;

    std::errc record(request_type type, uint16_t first, uint16_t last, bool fail)
    {
        if (fail) { return std::errc::device_or_resource_busy; }
        requests.push_back(request{type, first, last});
        return std::errc(0);
    }

    std::errc discover_primary_services(uint16_t, uint16_t first, uint16_t last) override {
        std::errc const error = record(request_type::services, first, last, fail_services);
        if (on_primary_services) { on_primary_services(); }
        return error;
    }
    std::errc discover_service_relationships(uint16_t, uint16_t, uint16_t) override {
        return std::errc(0);
    }
    std::errc discover_characteristics(uint16_t, uint16_t first, uint16_t last) override {
        return record(request_type::characteristics, first, last, fail_characteristics);
    }
    std::errc discover_descriptors(uint16_t, uint16_t first, uint16_t last) override {
        return record(request_type::descriptors, first, last, fail_descriptors);
    }
    std::errc discover_attributes(uint16_t, uint16_t first, uint16_t last) override {
        return record(request_type::attributes, first, last, false);
    }
    ble::att::handle_range gatt_handles_requested() const override {
        return requests.empty() ? ble::att::handle_range(0u, 0u)
                                : ble::att::handle_range(requests.back().first,
                                                         requests.back().last);
    }
};

struct completion_recorder: public ble::gattc::service_builder::completion_notify
{
    unsigned                count = 0u;
    ble::att::error_code    error = ble::att::error_code::unknown;

    void notify(ble::att::error_code error_code) override
    {
        ++count;
        error = error_code;
    }
};

constexpr uint16_t const connection_handle = 0x0001u;
constexpr auto     const success   = ble::att::error_code::success;
constexpr auto     const not_found = ble::att::error_code::attribute_not_found;

} // anonymous namespace

/**
 * GATT server layout:
 *   0x0001          service 0x1800 [0x0001, 0x0005]
 *   0x0002, 0x0003    characteristic A (decl, value)
 *   0x0004, 0x0005    characteristic B (decl, value)
 *   0x0006          service 0x180d [0x0006, 0xffff]
 *   0x0007, 0x0008    characteristic C (decl, value, notify)
 *   0x0009              CCCD 0x2902
 *   0x000a              CUD  0x2901
 *   0x000b              vendor specific 128-bit descriptor
 *   0x000c, 0x000d    characteristic D (decl, value)
 */
class ServiceBuilderTest: public ::testing::Test
{
protected:
    void SetUp() override
    {
        logger::instance().set_output_stream(os);

        for (auto& node : services)        { builder.free_list.services.push_back(node); }
        for (auto& node : characteristics) { builder.free_list.characteristics.push_back(node); }
        for (auto& node : descriptors)     { builder.free_list.descriptors.push_back(node); }
    }

    void TearDown() override
    {
        builder.release_services();
        builder.free_list.services.clear();
        builder.free_list.characteristics.clear();
        builder.free_list.descriptors.clear();
    }

    void discover_services()
    {
        ASSERT_EQ(builder.discover_services(connection_handle, container,
                                            ble::att::handle_minimum,
                                            ble::att::handle_maximum,
                                            &completion),
                  std::errc(0));

        builder.service_discovered(connection_handle, success, 0u,
                                   {0x0001u, 0x0005u}, ble::att::uuid(0x1800u), false);
        builder.service_discovered(connection_handle, success, 0u,
                                   {0x0006u, 0xffffu}, ble::att::uuid(0x180du), true);
    }

    void discover_characteristics()
    {
        ble::gatt::properties const read(ble::gatt::properties::read);
        ble::gatt::properties const notify(ble::gatt::properties::notify);

        builder.characteristic_discovered(connection_handle, success, 0u,
            0x0002u, 0x0003u, ble::att::uuid(0x2a00u), read, false);
        builder.characteristic_discovered(connection_handle, success, 0u,
            0x0004u, 0x0005u, ble::att::uuid(0x2a01u), read, false);
        builder.characteristic_discovered(connection_handle, success, 0u,
            0x0007u, 0x0008u, ble::att::uuid(0x2a37u), notify, false);
        builder.characteristic_discovered(connection_handle, success, 0u,
            0x000cu, 0x000du, ble::att::uuid(0x2a38u), read, true);

        // The server has no more characteristics after 0x000d.
        builder.characteristic_discovered(connection_handle, not_found, 0x000eu,
            ble::att::handle_invalid, ble::att::handle_invalid,
            ble::att::uuid(), ble::gatt::properties(), true);
    }

    ble::gatt::characteristic& characteristic_at(size_t service_index,
                                                 size_t characteristic_index)
    {
        auto service_iter = std::next(container.begin(), service_index);
        auto chr_iter = std::next(service_iter->characteristic_list.begin(),
                                  characteristic_index);
        return static_cast<ble::gatt::characteristic&>(*chr_iter);
    }

    fake_discovery_operations       operations;
    ble::gattc::service_builder     builder{operations};
    ble::gatt::service_container    container;
    completion_recorder             completion;

    std::array<ble::gatt::service, 4>           services;
    std::array<ble::gatt::characteristic, 8>    characteristics;
    std::array<ble::gatt::descriptor_base, 8>   descriptors;
};

TEST_F(ServiceBuilderTest, FullDiscovery)
{
    discover_services();
    discover_characteristics();

    // Characteristics A and B have no room for descriptors. Characteristic C
    // descriptor discovery must start after its value handle, not at its
    // declaration handle.
    ASSERT_FALSE(operations.requests.empty());
    EXPECT_EQ(operations.requests.back(),
              (request{request_type::descriptors, 0x0009u, 0x000bu}));
    EXPECT_EQ(completion.count, 0u);

    // An MTU limited response holds only two descriptors; the builder must
    // continue within characteristic C.
    builder.descriptor_discovered(connection_handle, success, 0u, 0x0009u,
        ble::att::uuid(ble::gatt::descriptor_type::cccd), false);
    builder.descriptor_discovered(connection_handle, success, 0u, 0x000au,
        ble::att::uuid(ble::gatt::descriptor_type::characteristic_user_description), true);
    EXPECT_EQ(operations.requests.back(),
              (request{request_type::descriptors, 0x000bu, 0x000bu}));

    boost::uuids::string_generator gen;
    ble::att::uuid const vendor_uuid(
        gen("12345678-1234-5678-1234-56789abcdef0"));
    builder.descriptor_discovered(connection_handle, success, 0u, 0x000bu,
                                  vendor_uuid, true);

    // Characteristic D is the last in the last service: its range runs to
    // the end of the service.
    EXPECT_EQ(operations.requests.back(),
              (request{request_type::descriptors, 0x000eu, 0xffffu}));
    EXPECT_EQ(completion.count, 0u);

    builder.descriptor_discovered(connection_handle, not_found, 0x000eu,
        ble::att::handle_invalid, ble::att::uuid(), true);

    EXPECT_EQ(completion.count, 1u);
    EXPECT_EQ(completion.error, success);

    // Properties are stored.
    ble::gatt::characteristic& chr_c = characteristic_at(1u, 0u);
    EXPECT_EQ(chr_c.value_handle, 0x0008u);
    EXPECT_EQ(chr_c.decl.properties.get(), ble::gatt::properties::notify);
    EXPECT_EQ(characteristic_at(0u, 0u).decl.properties.get(),
              ble::gatt::properties::read);

    // Only the three real descriptors are attached, with their types.
    ASSERT_EQ(std::distance(chr_c.descriptor_list.begin(),
                            chr_c.descriptor_list.end()), 3);
    auto desc_iter = chr_c.descriptor_list.begin();
    for (auto const& [handle, type] : {
             std::pair{0x0009u, ble::gatt::attribute_type::cccd},
             std::pair{0x000au, ble::gatt::attribute_type::cud},
             std::pair{0x000bu, ble::gatt::attribute_type::undefined}})
    {
        auto const& descriptor =
            static_cast<ble::gatt::descriptor_base const&>(*desc_iter++);
        EXPECT_EQ(descriptor.decl.handle, handle);
        EXPECT_EQ(descriptor.decl.attribute_type, type);
        EXPECT_EQ(descriptor.characteristic_ptr, &chr_c);
    }

    for (size_t chr_index : {0u, 1u})
    {
        EXPECT_TRUE(characteristic_at(0u, chr_index).descriptor_list.empty());
    }
    EXPECT_TRUE(characteristic_at(1u, 1u).descriptor_list.empty());
}

TEST_F(ServiceBuilderTest, NoDescriptorsCompletesWithSuccess)
{
    // Only characteristics without room for descriptors: discovery completes
    // after characteristic discovery ends with attribute_not_found, and must
    // still report success.
    discover_services();

    ble::gatt::properties const read(ble::gatt::properties::read);
    builder.characteristic_discovered(connection_handle, success, 0u,
        0x0002u, 0x0003u, ble::att::uuid(0x2a00u), read, true);
    builder.characteristic_discovered(connection_handle, success, 0u,
        0x0004u, 0x0005u, ble::att::uuid(0x2a01u), read, true);

    // A server whose last characteristic value is at 0xffff ends discovery
    // without a further request.
    builder.characteristic_discovered(connection_handle, success, 0u,
        0xfffeu, 0xffffu, ble::att::uuid(0x2a37u), read, true);

    EXPECT_EQ(completion.count, 1u);
    EXPECT_EQ(completion.error, success);
    for (auto const& req : operations.requests)
    {
        EXPECT_NE(req.type, request_type::descriptors);
    }
}

TEST_F(ServiceBuilderTest, AttributeNotFoundEndingCompletesWithSuccess)
{
    discover_services();

    ble::gatt::properties const read(ble::gatt::properties::read);
    builder.characteristic_discovered(connection_handle, success, 0u,
        0x0002u, 0x0003u, ble::att::uuid(0x2a00u), read, true);
    builder.characteristic_discovered(connection_handle, not_found, 0x0004u,
        ble::att::handle_invalid, ble::att::handle_invalid,
        ble::att::uuid(), ble::gatt::properties(), true);

    // Characteristic 0x0002 is the only one; its range runs to 0x0005 (the
    // end of service 0x0001), so descriptors are requested in [0x0004, 0x0005].
    EXPECT_EQ(operations.requests.back(),
              (request{request_type::descriptors, 0x0004u, 0x0005u}));
    builder.descriptor_discovered(connection_handle, not_found, 0x0004u,
        ble::att::handle_invalid, ble::att::uuid(), true);

    EXPECT_EQ(completion.count, 1u);
    EXPECT_EQ(completion.error, success);
}

TEST_F(ServiceBuilderTest, RequestFailureNotifiesClient)
{
    operations.fail_characteristics = true;
    discover_services();

    EXPECT_EQ(completion.count, 1u);
    EXPECT_EQ(completion.error, ble::att::error_code::unknown);
}

TEST_F(ServiceBuilderTest, DescriptorRequestFailureNotifiesClient)
{
    operations.fail_descriptors = true;
    discover_services();
    discover_characteristics();

    EXPECT_EQ(completion.count, 1u);
    EXPECT_EQ(completion.error, ble::att::error_code::unknown);
}

TEST_F(ServiceBuilderTest, ReleaseServicesReturnsAndResetsNodes)
{
    discover_services();
    discover_characteristics();
    builder.descriptor_discovered(connection_handle, success, 0u, 0x0009u,
        ble::att::uuid(ble::gatt::descriptor_type::cccd), true);

    builder.release_services();

    EXPECT_TRUE(container.empty());
    EXPECT_EQ(std::distance(builder.free_list.services.begin(),
                            builder.free_list.services.end()), 4);
    EXPECT_EQ(std::distance(builder.free_list.characteristics.begin(),
                            builder.free_list.characteristics.end()), 8);
    EXPECT_EQ(std::distance(builder.free_list.descriptors.begin(),
                            builder.free_list.descriptors.end()), 8);

    for (auto const& chr : characteristics)
    {
        EXPECT_EQ(chr.decl.properties.get(), 0u);
        EXPECT_EQ(chr.value_handle, ble::att::handle_invalid);
    }
    for (auto const& descriptor : descriptors)
    {
        EXPECT_EQ(descriptor.characteristic_ptr, nullptr);
        EXPECT_EQ(descriptor.decl.attribute_type,
                  ble::gatt::attribute_type::undefined);
    }

    // A descriptor response after release is ignored rather than crashing.
    builder.descriptor_discovered(connection_handle, success, 0u, 0x000au,
        ble::att::uuid(ble::gatt::descriptor_type::characteristic_user_description), true);
}

TEST_F(ServiceBuilderTest, DroppedServiceCharacteristicsAreNotMisattributed)
{
    // Only one service node is available; the second service is dropped.
    while (std::distance(builder.free_list.services.begin(),
                         builder.free_list.services.end()) > 1)
    {
        builder.free_list.services.pop_back();
    }

    discover_services();
    ASSERT_EQ(std::distance(container.begin(), container.end()), 1);
    EXPECT_EQ(container.front().end_handle, 0x0005u);

    discover_characteristics();

    // Characteristics C and D (in the dropped service) are not attached to
    // service 0x1800, which keeps only A and B.
    ble::gatt::service const& service = container.front();
    EXPECT_EQ(std::distance(service.characteristic_list.begin(),
                            service.characteristic_list.end()), 2);

    // B is the last characteristic of service 0x1800 and ends with it at
    // 0x0005; it has no room for descriptors, so discovery completes.
    EXPECT_EQ(completion.count, 1u);
    EXPECT_EQ(completion.error, success);
    for (auto const& req : operations.requests)
    {
        EXPECT_NE(req.type, request_type::descriptors);
    }

    // Restore the nodes removed above so TearDown() can clear them.
    for (size_t index = 1u; index < services.size(); ++index)
    {
        builder.free_list.services.push_back(services[index]);
    }
}

TEST_F(ServiceBuilderTest, ServiceEndHandleIsStoredAndReleased)
{
    discover_services();
    auto iter = container.begin();
    EXPECT_EQ(iter->end_handle, 0x0005u);
    ++iter;
    EXPECT_EQ(iter->end_handle, 0xffffu);

    builder.release_services();
    for (auto const& service : services)
    {
        EXPECT_EQ(service.end_handle, ble::att::handle_invalid);
    }
}

TEST_F(ServiceBuilderTest, ResponseBeforeRequestReturns)
{
    // The first response arrives before discover_primary_services() returns.
    operations.on_primary_services = [this]() {
        operations.on_primary_services = nullptr;
        builder.service_discovered(connection_handle, success, 0u,
                                   {0x0001u, 0xffffu}, ble::att::uuid(0x1800u), true);
    };

    ASSERT_EQ(builder.discover_services(connection_handle, container,
                                        ble::att::handle_minimum,
                                        ble::att::handle_maximum,
                                        &completion),
              std::errc(0));

    ASSERT_EQ(std::distance(container.begin(), container.end()), 1);
    EXPECT_EQ(container.front().decl.handle, 0x0001u);
    EXPECT_EQ(operations.requests.back(),
              (request{request_type::characteristics, 0x0001u, 0xffffu}));
}

TEST_F(ServiceBuilderTest, NonEmptyContainerIsRejected)
{
    discover_services();
    discover_characteristics();
    ASSERT_FALSE(container.empty());

    // Discovery is still in progress (descriptor discovery is pending).
    EXPECT_EQ(builder.discover_services(connection_handle, container,
                                        ble::att::handle_minimum,
                                        ble::att::handle_maximum, &completion),
              std::errc::operation_in_progress);

    // Complete descriptor discovery for characteristics C and D.
    builder.descriptor_discovered(connection_handle, not_found, 0x0009u,
        ble::att::handle_invalid, ble::att::uuid(), true);
    builder.descriptor_discovered(connection_handle, not_found, 0x000eu,
        ble::att::handle_invalid, ble::att::uuid(), true);
    ASSERT_EQ(completion.count, 1u);
    size_t const request_count = operations.requests.size();

    // Discovering into the same, populated, container is rejected.
    EXPECT_EQ(builder.discover_services(connection_handle, container,
                                        ble::att::handle_minimum,
                                        ble::att::handle_maximum, &completion),
              std::errc::invalid_argument);

    // Discovering into another container before releasing is rejected.
    ble::gatt::service_container other;
    EXPECT_EQ(builder.discover_services(connection_handle, other,
                                        ble::att::handle_minimum,
                                        ble::att::handle_maximum, &completion),
              std::errc::device_or_resource_busy);

    // Rejected attempts issue no request.
    EXPECT_EQ(operations.requests.size(), request_count);
    EXPECT_EQ(completion.count, 1u);

    // After release, discovery may start again.
    builder.release_services();
    EXPECT_EQ(builder.discover_services(connection_handle, container,
                                        ble::att::handle_minimum,
                                        ble::att::handle_maximum, &completion),
              std::errc(0));
}

TEST_F(ServiceBuilderTest, FailedStartRestoresState)
{
    operations.fail_services = true;
    EXPECT_NE(builder.discover_services(connection_handle, container,
                                        ble::att::handle_minimum,
                                        ble::att::handle_maximum, &completion),
              std::errc(0));
    EXPECT_EQ(completion.count, 0u);

    // No discovery is in progress: a stray response is ignored.
    builder.service_discovered(connection_handle, success, 0u,
                               {0x0001u, 0xffffu}, ble::att::uuid(0x1800u), true);
    EXPECT_TRUE(container.empty());
    EXPECT_EQ(completion.count, 0u);

    // A later attempt succeeds.
    operations.fail_services = false;
    EXPECT_EQ(builder.discover_services(connection_handle, container,
                                        ble::att::handle_minimum,
                                        ble::att::handle_maximum, &completion),
              std::errc(0));
}

TEST_F(ServiceBuilderTest, ResponsesAfterCompletionAreIgnored)
{
    discover_services();
    builder.characteristic_discovered(connection_handle, not_found, 0x0001u,
        ble::att::handle_invalid, ble::att::handle_invalid,
        ble::att::uuid(), ble::gatt::properties(), true);
    ASSERT_EQ(completion.count, 1u);

    builder.service_discovered(connection_handle, success, 0u,
                               {0x0010u, 0xffffu}, ble::att::uuid(0x1801u), true);
    builder.characteristic_discovered(connection_handle, success, 0u,
        0x0002u, 0x0003u, ble::att::uuid(0x2a00u), ble::gatt::properties(), true);

    EXPECT_EQ(std::distance(container.begin(), container.end()), 2);
    for (auto const& service : container)
    {
        EXPECT_TRUE(service.characteristic_list.empty());
    }
    EXPECT_EQ(completion.count, 1u);
}

TEST_F(ServiceBuilderTest, EmptyServiceResponseStartsCharacteristics)
{
    ASSERT_EQ(builder.discover_services(connection_handle, container,
                                        ble::att::handle_minimum,
                                        ble::att::handle_maximum, &completion),
              std::errc(0));

    // The last service ends below 0xffff: the next request finds nothing.
    builder.service_discovered(connection_handle, success, 0u,
                               {0x0001u, 0x0005u}, ble::att::uuid(0x1800u), true);
    ASSERT_EQ(operations.requests.back(),
              (request{request_type::services, 0x0006u, 0xffffu}));

    builder.service_discovered(connection_handle, not_found, 0x0006u,
        {ble::att::handle_invalid, ble::att::handle_invalid},
        ble::att::uuid(), true);

    EXPECT_EQ(operations.requests.back(),
              (request{request_type::characteristics, 0x0001u, 0xffffu}));
    EXPECT_EQ(std::distance(container.begin(), container.end()), 1);
}

TEST_F(ServiceBuilderTest, DiscoveryFailedNotifiesOnce)
{
    discover_services();
    ASSERT_TRUE(builder.is_discovering(connection_handle));

    builder.discovery_failed(connection_handle, ble::att::error_code::unknown);
    EXPECT_FALSE(builder.is_discovering(connection_handle));
    EXPECT_EQ(completion.count, 1u);
    EXPECT_EQ(completion.error, ble::att::error_code::unknown);

    builder.discovery_failed(connection_handle, ble::att::error_code::unknown);
    EXPECT_EQ(completion.count, 1u);

    // Discovery may be started again.
    builder.release_services();
    discover_services();
    EXPECT_TRUE(builder.is_discovering(connection_handle));
}

TEST_F(ServiceBuilderTest, DiscoveryFailedNeverReportsSuccess)
{
    discover_services();
    builder.discovery_failed(connection_handle, success);
    EXPECT_EQ(completion.count, 1u);
    EXPECT_EQ(completion.error, ble::att::error_code::unknown);
}

TEST_F(ServiceBuilderTest, OtherConnectionsAreIgnored)
{
    uint16_t const other = connection_handle + 1u;
    ble::gatt::properties const read(ble::gatt::properties::read);

    discover_services();
    EXPECT_FALSE(builder.is_discovering(other));

    size_t const requests = operations.requests.size();
    builder.service_discovered(other, success, 0u, {0x0020u, 0x0030u},
                               ble::att::uuid(0x1801u), true);
    builder.characteristic_discovered(other, success, 0u, 0x0002u, 0x0003u,
                                      ble::att::uuid(0x2a00u), read, true);
    builder.attribute_discovered(other, not_found, 0x0001u,
        ble::att::handle_invalid, ble::att::uuid(), true);
    builder.discovery_failed(other, ble::att::error_code::unknown);

    EXPECT_EQ(operations.requests.size(), requests);
    EXPECT_EQ(std::distance(container.begin(), container.end()), 2);
    EXPECT_TRUE(container.front().characteristic_list.empty());

    discover_characteristics();
    size_t const descriptor_requests = operations.requests.size();
    builder.descriptor_discovered(other, success, 0u, 0x0009u,
        ble::att::uuid(ble::gatt::descriptor_type::cccd), true);

    EXPECT_EQ(operations.requests.size(), descriptor_requests);
    EXPECT_TRUE(characteristic_at(1u, 0u).descriptor_list.empty());
    EXPECT_EQ(completion.count, 0u);
    EXPECT_TRUE(builder.is_discovering(connection_handle));
}

TEST_F(ServiceBuilderTest, AttributeDiscoveryCompletes)
{
    ASSERT_EQ(builder.discover_attributes(connection_handle, container,
                                          0x0001u, 0x0010u, &completion),
              std::errc(0));

    builder.attribute_discovered(connection_handle, success, 0u, 0x0004u,
                                 ble::att::uuid(0x2800u), true);
    EXPECT_EQ(operations.requests.back(),
              (request{request_type::attributes, 0x0005u, 0x0010u}));
    EXPECT_EQ(completion.count, 0u);

    builder.attribute_discovered(connection_handle, not_found, 0x0005u,
        ble::att::handle_invalid, ble::att::uuid(), true);
    EXPECT_EQ(completion.count, 1u);
    EXPECT_EQ(completion.error, success);
    EXPECT_FALSE(builder.is_discovering(connection_handle));
}

TEST_F(ServiceBuilderTest, ExtendedPropertiesBitIsStored)
{
    uint16_t const props = ble::gatt::properties::write |
                           ble::gatt::properties::extended;
    discover_services();
    builder.characteristic_discovered(connection_handle, success, 0u,
        0x0007u, 0x0008u, ble::att::uuid(0x2a37u),
        ble::gatt::properties(props), true);

    EXPECT_EQ(characteristic_at(1u, 0u).decl.properties.get(), props);
}
