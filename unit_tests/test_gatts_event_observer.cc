/**
 * @file test_gatts_event_observer.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 *
 * Test the default replies made by ble::gatts::event_observer and by
 * ble::gattc::event_observer.
 */

#include "gtest/gtest.h"

#include "ble/gap_connection.h"
#include "ble/gatts_event_observer.h"
#include "ble/gatts_operations.h"
#include "ble/profile_connectable.h"

#include <vector>

namespace
{

struct fake_stack: public ble::stack
{
    std::errc init(unsigned int, unsigned int) override { return std::errc(0); }
    std::errc set_mtu_max_size(ble::att::length_t mtu) override {
        this->constraints_.att_mtu_maximum_length = mtu;
        return std::errc(0);
    }
    std::errc enable() override  { return std::errc(0); }
    std::errc disable() override { return std::errc(0); }
    bool is_enabled() const override { return true; }
    version get_version() const override { return version{}; }
};

struct fake_gap_operations: public ble::gap::operations
{
    status connect(ble::gap::address const&,
                   ble::gap::connection_parameters const&) override { return status::success; }
    status connect_cancel() override { return status::success; }
    status disconnect(uint16_t, ble::hci::error_code) override { return status::success; }
    status connection_parameter_update_request(
        uint16_t, ble::gap::connection_parameters const&) override { return status::success; }
    status link_layer_length_update_request(
        uint16_t, uint16_t, uint16_t, uint16_t, uint16_t) override { return status::success; }
    status phy_update_request(
        uint16_t, ble::gap::phy_layer_parameters,
        ble::gap::phy_layer_parameters) override { return status::success; }
    status pairing_request(
        uint16_t, bool, ble::gap::security::pairing_request const&) override { return status::success; }
    status pairing_response(
        uint16_t, bool, ble::gap::security::pairing_response const&) override { return status::success; }
    status security_authentication_key_response(
        uint16_t, uint8_t, uint8_t*) override { return status::success; }
    status pairing_dhkey_response(
        uint16_t, ble::gap::security::dhkey const&) override { return status::success; }
};

/// Records the replies made by the observer.
struct fake_gatts_operations: public ble::gatts::operations
{
    struct authorize_reply
    {
        bool                    is_read;
        uint16_t                connection_handle;
        uint16_t                attribute_handle;
        ble::att::error_code    error;
    };

    std::vector<authorize_reply>    authorize_replies;
    std::vector<ble::att::length_t> mtu_replies;

    ble::att::length_t notify(uint16_t, uint16_t, ble::att::length_t,
                              ble::att::length_t, void const*) override { return 0u; }
    ble::att::length_t indicate(uint16_t, uint16_t, ble::att::length_t,
                                ble::att::length_t, void const*) override { return 0u; }
    std::errc read_authorize_reply(uint16_t connection, uint16_t attribute,
                                   ble::att::error_code error, bool,
                                   ble::att::length_t, ble::att::length_t,
                                   void const*) override {
        authorize_replies.push_back({true, connection, attribute, error});
        return std::errc(0);
    }
    std::errc write_authorize_reply(uint16_t connection, uint16_t attribute,
                                    ble::att::error_code error, bool,
                                    ble::att::length_t, ble::att::length_t,
                                    void const*) override {
        authorize_replies.push_back({false, connection, attribute, error});
        return std::errc(0);
    }
    std::errc exchange_mtu_reply(uint16_t, ble::att::length_t mtu) override {
        mtu_replies.push_back(mtu);
        return std::errc(0);
    }
    std::errc service_add(ble::gatt::service&) override { return std::errc(0); }
};

struct fake_gattc_operations: public ble::gattc::operations
{
    ble::att::length_t requested = 0u;
    std::vector<std::pair<uint16_t, uint16_t>> confirmed;

    using length_t = ble::att::length_t;
    std::errc read(uint16_t, uint16_t, length_t) override { return std::errc(0); }
    std::errc write_request(uint16_t, uint16_t, void const*, length_t, length_t) override { return std::errc(0); }
    std::errc write_command(uint16_t, uint16_t, void const*, length_t, length_t) override { return std::errc(0); }
    std::errc write_command_signed(uint16_t, uint16_t, void const*, length_t, length_t) override { return std::errc(0); }
    std::errc write_prepare(uint16_t, uint16_t, void const*, length_t, length_t) override { return std::errc(0); }
    std::errc write_execute(uint16_t, uint16_t, void const*, length_t, length_t) override { return std::errc(0); }
    std::errc write_cancel(uint16_t, uint16_t, void const*, length_t, length_t) override { return std::errc(0); }
    std::errc handle_value_confirm(uint16_t connection, uint16_t attribute) override {
        confirmed.push_back({connection, attribute});
        return std::errc(0);
    }
    std::errc exchange_mtu_request(uint16_t, length_t) override { return std::errc(0); }
    length_t mtu_size_requested() const override { return requested; }
};

struct fake_discovery_operations: public ble::gattc::discovery_operations
{
    std::errc discover_primary_services(uint16_t, uint16_t, uint16_t) override { return std::errc(0); }
    std::errc discover_service_relationships(uint16_t, uint16_t, uint16_t) override { return std::errc(0); }
    std::errc discover_characteristics(uint16_t, uint16_t, uint16_t) override { return std::errc(0); }
    std::errc discover_descriptors(uint16_t, uint16_t, uint16_t) override { return std::errc(0); }
    std::errc discover_attributes(uint16_t, uint16_t, uint16_t) override { return std::errc(0); }
    ble::att::handle_range gatt_handles_requested() const override { return {0u, 0u}; }
};

constexpr uint16_t const connection_handle = 0x0003u;

class GattsEventObserverTest: public ::testing::Test
{
protected:
    /// Call once the connectable exists.
    void connect()
    {
        uint8_t const octets[ble::gap::address::octet_length] = {};
        ble::gap::address const peer(octets, uint8_t{0u});
        static_cast<ble::gap::event_observer&>(connection).connect(
            connection_handle, peer, 0u);
    }

    fake_stack                      stack;
    fake_gap_operations             gap_operations;
    ble::gap::connection            connection{gap_operations};
    ble::gatts::event_observer      observer;
    fake_gatts_operations           gatts_operations;
    ble::gattc::event_observer      gattc_observer;
    fake_gattc_operations           gattc_operations;
    fake_discovery_operations       discovery_operations;
    ble::gattc::service_builder     service_builder{discovery_operations};
};

/// A GATT server only.
class GattsServerTest: public GattsEventObserverTest
{
protected:
    void SetUp() override { connect(); }
    ble::profile::connectable connectable{stack, connection, observer, gatts_operations};
};

/// Both a GATT server and client.
class GattsDualTest: public GattsEventObserverTest
{
protected:
    void SetUp() override { connect(); }
    ble::profile::connectable connectable{
        stack, connection, observer, gatts_operations,
        gattc_observer, gattc_operations, service_builder};
};

using op_code    = ble::att::op_code;
using error_code = ble::att::error_code;

TEST_F(GattsServerTest, ReadAuthorizationIsDenied)
{
    observer.read_authorization_request(connection_handle, 0x0010u, 0u);

    ASSERT_EQ(gatts_operations.authorize_replies.size(), 1u);
    auto const& reply = gatts_operations.authorize_replies[0];
    EXPECT_TRUE(reply.is_read);
    EXPECT_EQ(reply.connection_handle, connection_handle);
    EXPECT_EQ(reply.attribute_handle, 0x0010u);
    EXPECT_EQ(reply.error, error_code::insufficient_authorization);
}

TEST_F(GattsServerTest, WriteAuthorizationIsDenied)
{
    uint8_t const data = 1u;
    for (auto const& [op, error] : {
             std::pair{op_code::write_request,         error_code::insufficient_authorization},
             std::pair{op_code::write_prepare_request, error_code::request_not_supported},
             std::pair{op_code::write_execute_request, error_code::request_not_supported}})
    {
        gatts_operations.authorize_replies.clear();
        observer.write_authorization_request(
            connection_handle, 0x0011u, op, true, 0u, 1u, &data);

        ASSERT_EQ(gatts_operations.authorize_replies.size(), 1u);
        EXPECT_FALSE(gatts_operations.authorize_replies[0].is_read);
        EXPECT_EQ(gatts_operations.authorize_replies[0].attribute_handle, 0x0011u);
        EXPECT_EQ(gatts_operations.authorize_replies[0].error, error);
    }
}

TEST_F(GattsServerTest, OtherConnectionsAreNotAnswered)
{
    uint16_t const other = connection_handle + 1u;
    observer.read_authorization_request(other, 0x0010u, 0u);
    observer.write_authorization_request(
        other, 0x0010u, op_code::write_request, true, 0u, 0u, nullptr);
    observer.exchange_mtu_request(other, 100u);

    EXPECT_TRUE(gatts_operations.authorize_replies.empty());
    EXPECT_TRUE(gatts_operations.mtu_replies.empty());
}

TEST_F(GattsServerTest, MtuReplyIsClamped)
{
    stack.set_mtu_max_size(200u);
    for (ble::att::length_t const mtu : {10u, 23u, 100u, 200u, 500u})
    {
        observer.exchange_mtu_request(connection_handle, mtu);
    }
    EXPECT_EQ(gatts_operations.mtu_replies,
              (std::vector<ble::att::length_t>{23u, 23u, 100u, 200u, 200u}));
}

TEST_F(GattsDualTest, MtuReplyMatchesClientRequest)
{
    // Nothing requested as a client: accept the peer's value.
    observer.exchange_mtu_request(connection_handle, 100u);

    gattc_operations.requested = 240u;
    observer.exchange_mtu_request(connection_handle, 100u);
    observer.exchange_mtu_request(connection_handle, 500u);

    EXPECT_EQ(gatts_operations.mtu_replies,
              (std::vector<ble::att::length_t>{100u, 240u, 240u}));
}

TEST_F(GattsDualTest, IndicationIsConfirmed)
{
    uint8_t const data[] = {1u, 2u};
    gattc_observer.handle_notification(connection_handle, error_code::success,
                                       0u, 0x0020u, data, sizeof(data));
    EXPECT_TRUE(gattc_operations.confirmed.empty());

    gattc_observer.handle_indication(connection_handle, error_code::success,
                                     0u, 0x0021u, data, sizeof(data));
    EXPECT_EQ(gattc_operations.confirmed,
              (std::vector<std::pair<uint16_t, uint16_t>>{{connection_handle, 0x0021u}}));
}

} // anonymous namespace
