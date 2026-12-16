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
#include "ble/gatts_value_notify.h"
#include "ble/service/battery_service.h"
#include "ble/profile_connectable.h"
#include "ble/gatt_descriptors.h"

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
    std::vector<uint16_t> disconnects;
    status disconnect(uint16_t handle, ble::hci::error_code) override {
        this->disconnects.push_back(handle);
        return status::success;
    }
    status connection_parameter_update_request(
        uint16_t, ble::gap::connection_parameters const&) override { return status::success; }
    status link_layer_length_update_request(
        uint16_t, uint16_t, uint16_t, uint16_t, uint16_t) override { return status::success; }
    status phy_update_request(
        uint16_t, ble::gap::phy_layer_parameters,
        ble::gap::phy_layer_parameters) override { return status::success; }
    status connection_secure(uint16_t) override { return status::success; }
    status pairing_request(
        uint16_t, bool, ble::gap::security::pairing_request const&) override { return status::success; }
    status pairing_response(
        uint16_t, bool, ble::gap::security::pairing_response const&) override { return status::success; }
    status security_authentication_key_response(
        uint16_t, uint8_t, uint8_t const*) override { return status::success; }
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

    struct value_sent
    {
        bool                    is_notify;
        uint16_t                connection_handle;
        uint16_t                attribute_handle;
        std::vector<uint8_t>    data;
    };

    std::vector<value_sent> values_sent;
    std::errc               send_result = std::errc(0);
    std::errc               add_result  = std::errc(0);

    std::errc send(bool is_notify, uint16_t connection, uint16_t attribute,
                   ble::att::length_t length, void const* data)
    {
        uint8_t const* const bytes = static_cast<uint8_t const*>(data);
        values_sent.push_back({is_notify, connection, attribute,
                               std::vector<uint8_t>(bytes, bytes + length)});
        return send_result;
    }

    std::errc notify(uint16_t connection, uint16_t attribute, ble::att::length_t,
                     ble::att::length_t length, void const* data) override {
        return send(true, connection, attribute, length, data);
    }
    std::errc indicate(uint16_t connection, uint16_t attribute, ble::att::length_t,
                       ble::att::length_t length, void const* data) override {
        return send(false, connection, attribute, length, data);
    }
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
    std::errc service_add(ble::gatt::service&) override { return add_result; }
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
    void mtu_size_requested_clear() override { requested = 0u; }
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

TEST_F(GattsServerTest, TimeoutLeavesDisconnectToDispatcher)
{
    // The event dispatcher disconnects after an ATT timeout; the observer
    // must not request a second disconnect.
    observer.timeout(connection_handle + 1u, 0u);   // Another connection.
    observer.timeout(connection_handle, 0u);
    EXPECT_TRUE(gap_operations.disconnects.empty());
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

TEST_F(GattsDualTest, DisconnectClearsMtuRequest)
{
    stack.set_mtu_max_size(200u);
    gattc_operations.requested = 240u;

    static_cast<ble::gap::event_observer&>(connection).disconnect(
        connection_handle, ble::hci::error_code::remote_user_terminated_connection);
    EXPECT_EQ(gattc_operations.requested, 0u);

    // The next connection replies as if nothing had been requested.
    connect();
    observer.exchange_mtu_request(connection_handle, 100u);
    EXPECT_EQ(gatts_operations.mtu_replies, (std::vector<ble::att::length_t>{100u}));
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

/// Records the values written to the CCCD.
struct recording_cccd: public ble::gatt::cccd
{
    using ble::gatt::cccd::cccd;
    std::vector<uint16_t> written;

    ble::att::length_t write(ble::att::op_code op, ble::att::length_t offset,
                             ble::att::length_t length, void const* data) override
    {
        ble::att::length_t const result =
            ble::gatt::cccd::write(op, offset, length, data);
        written.push_back(configuration_bits);
        return result;
    }
};

class CccdTest: public GattsServerTest
{
protected:
    void SetUp() override
    {
        GattsServerTest::SetUp();
        characteristic_1.descriptor_add(cccd_1);
        characteristic_2.descriptor_add(cccd_2);
        service.characteristic_add(characteristic_1);
        service.characteristic_add(characteristic_2);
        connectable.service_add(service);
    }

    void TearDown() override { connectable.service_container.clear(); }

    static constexpr uint16_t props = ble::gatt::properties::notify;
    ble::gatt::service          service{0x180fu, ble::gatt::attribute_type::primary_service};
    ble::gatt::characteristic   characteristic_1{0x2a19u, props};
    ble::gatt::characteristic   characteristic_2{0x2a1au, props};
    recording_cccd              cccd_1{characteristic_1};
    recording_cccd              cccd_2{characteristic_2};
};

using bits = std::vector<uint16_t>;

TEST_F(CccdTest, SetWritesOnlyWhenChanged)
{
    using ble::gatt::service_container;
    service_container::cccd_set(cccd_1, 0u);
    EXPECT_EQ(cccd_1.written, bits{});

    service_container::cccd_set(cccd_1, ble::gatt::cccd::notification_enable);
    service_container::cccd_set(cccd_1, ble::gatt::cccd::notification_enable);
    EXPECT_EQ(cccd_1.written, (bits{1u}));
    EXPECT_TRUE(cccd_1.notifications_enabled());
    EXPECT_FALSE(cccd_2.notifications_enabled());
}

TEST_F(CccdTest, ForEachVisitsEachCccd)
{
    std::vector<ble::gatt::attribute*> visited;
    connectable.service_container.cccd_for_each(
        [&visited](ble::gatt::attribute& cccd) { visited.push_back(&cccd); });
    EXPECT_EQ(visited, (std::vector<ble::gatt::attribute*>{&cccd_1, &cccd_2}));
}

TEST_F(CccdTest, DisconnectClearsCccds)
{
    uint16_t const enable = ble::gatt::cccd::notification_enable;
    cccd_1.write(op_code::write_request, 0u, sizeof(enable), &enable);
    ASSERT_TRUE(cccd_1.notifications_enabled());

    static_cast<ble::gap::event_observer&>(connection).disconnect(
        connection_handle, ble::hci::error_code::remote_user_terminated_connection);

    // Cleared by a write, so that the characteristic acts upon it.
    EXPECT_FALSE(cccd_1.notifications_enabled());
    EXPECT_EQ(cccd_1.written, (bits{1u, 0u}));
    EXPECT_EQ(cccd_2.written, bits{});
}

TEST_F(CccdTest, AttributeWriteIsLimitedToTheValue)
{
    uint8_t const data[] = {0x01u, 0x02u, 0x03u};

    EXPECT_EQ(cccd_1.write(op_code::write_request, 0u, 0u, data), 0u);
    EXPECT_EQ(cccd_1.write(op_code::write_request, 2u, 1u, data), 0u);  // At the end.
    EXPECT_EQ(cccd_1.write(op_code::write_request, 9u, 1u, data), 0u);  // Beyond it.
    EXPECT_EQ(cccd_1.configuration_bits, 0u);

    EXPECT_EQ(cccd_1.write(op_code::write_request, 1u, 3u, data), 1u);  // Truncated.
    EXPECT_EQ(cccd_1.configuration_bits, 0x0100u);
    EXPECT_EQ(cccd_1.write(op_code::write_request, 0u, 3u, data), 2u);
    EXPECT_EQ(cccd_1.configuration_bits, 0x0201u);
}

TEST_F(CccdTest, ReadOnlyAttributeIsNotWritten)
{
    cccd_1.decl.handle = 0x0010u;
    cccd_2.decl.handle = 0x0020u;
    cccd_2.decl.properties.set(ble::gatt::properties::read);

    uint16_t const enable = ble::gatt::cccd::notification_enable;
    for (uint16_t const handle : {cccd_1.decl.handle, cccd_2.decl.handle})
    {
        observer.write(connection_handle, handle, op_code::write_request, false,
                       0u, sizeof(enable), &enable);
    }

    EXPECT_EQ(cccd_1.written, (bits{1u}));
    EXPECT_EQ(cccd_2.written, bits{});
}

/// A GATT client only.
class GattcClientTest: public GattsEventObserverTest
{
protected:
    void SetUp() override { connect(); }
    ble::profile::connectable connectable{
        stack, connection, gattc_observer, gattc_operations, service_builder};
};

TEST_F(GattcClientTest, DisconnectLeavesDiscoveredServices)
{
    // A discovered CCCD is a descriptor_base; it holds no value.
    ble::gatt::service         service{0x180fu, ble::gatt::attribute_type::primary_service};
    ble::gatt::characteristic  characteristic{0x2a19u, ble::gatt::properties::notify};
    ble::gatt::descriptor_base descriptor(
        characteristic, ble::gatt::attribute_type::cccd, 0u);
    characteristic.descriptor_add(descriptor);
    service.characteristic_add(characteristic);
    connectable.service_container.push_back(service);

    static_cast<ble::gap::event_observer&>(connection).disconnect(
        connection_handle, ble::hci::error_code::remote_user_terminated_connection);

    EXPECT_FALSE(connection.is_connected());
    EXPECT_FALSE(connectable.service_container.empty());
    connectable.service_container.clear();
}

class ValueNotifyTest: public CccdTest
{
protected:
    void SetUp() override
    {
        CccdTest::SetUp();
        characteristic_1.value_handle = 0x0030u;
    }

    void enable(uint16_t configuration_bits) {
        ble::gatt::service_container::cccd_set(cccd_1, configuration_bits);
    }

    std::errc send() {
        return ble::gatts::value_notify(characteristic_1, cccd_1, data, sizeof(data));
    }

    static constexpr uint16_t notifications = ble::gatt::cccd::notification_enable;
    static constexpr uint16_t indications   = ble::gatt::cccd::indication_enable;
    uint8_t const data[3] = {1u, 2u, 3u};
};

TEST_F(ValueNotifyTest, NothingSentUnlessEnabled)
{
    EXPECT_EQ(send(), std::errc::operation_not_permitted);
    EXPECT_TRUE(gatts_operations.values_sent.empty());
}

TEST_F(ValueNotifyTest, NotifiesOrIndicates)
{
    // When the client has enabled both a notification is sent.
    for (auto const& [bits, is_notify] : {
             std::pair{notifications, true},
             std::pair{indications, false},
             std::pair{uint16_t(notifications | indications), true}})
    {
        gatts_operations.values_sent.clear();
        enable(bits);
        EXPECT_EQ(send(), std::errc(0));

        ASSERT_EQ(gatts_operations.values_sent.size(), 1u);
        auto const& sent = gatts_operations.values_sent[0];
        EXPECT_EQ(sent.is_notify, is_notify);
        EXPECT_EQ(sent.connection_handle, connection_handle);
        EXPECT_EQ(sent.attribute_handle, 0x0030u);
        EXPECT_EQ(sent.data, (std::vector<uint8_t>{1u, 2u, 3u}));
    }
}

TEST_F(ValueNotifyTest, ReportsErrors)
{
    enable(notifications);
    gatts_operations.send_result = std::errc::resource_unavailable_try_again;
    EXPECT_TRUE(ble::gatts::is_send_pending(send()));
    gatts_operations.send_result = std::errc::device_or_resource_busy;
    EXPECT_TRUE(ble::gatts::is_send_pending(send()));
    gatts_operations.send_result = std::errc::not_connected;
    EXPECT_FALSE(ble::gatts::is_send_pending(send()));
    EXPECT_FALSE(ble::gatts::is_send_pending(std::errc(0)));
}

TEST_F(ValueNotifyTest, NothingSentWhenDisconnected)
{
    enable(notifications);
    static_cast<ble::gap::event_observer&>(connection).disconnect(
        connection_handle, ble::hci::error_code::remote_user_terminated_connection);
    enable(notifications);

    EXPECT_EQ(send(), std::errc::not_connected);
    EXPECT_TRUE(gatts_operations.values_sent.empty());
}

TEST_F(ValueNotifyTest, NotPartOfAService)
{
    ble::gatt::characteristic characteristic(0x2a19u, props);
    ble::gatt::cccd           cccd(characteristic);
    EXPECT_EQ(ble::gatts::value_notify(characteristic, cccd, data, sizeof(data)),
              std::errc::not_connected);
}

TEST_F(GattsServerTest, BatteryNotifiesWhenChanged)
{
    ble::service::battery_service     battery_service;
    ble::service::battery_level       level;
    ble::service::battery_power_state state;
    battery_service.characteristic_add(level);
    battery_service.characteristic_add(state);
    EXPECT_EQ(connectable.service_add(battery_service), std::errc(0));
    level.value_handle = 0x0040u;
    state.value_handle = 0x0043u;

    using power = ble::service::battery_power_state;
    auto const set_state = [&state] {
        state.write_battery_power_state(power::presence::present,
                                        power::discharging::discharging,
                                        power::charging::not_charging,
                                        power::level::good);
    };

    // Not enabled: the value is set but is not sent.
    level.write_battery_percentage(50u);
    EXPECT_EQ(level.read_battery_percentage(), 50u);
    EXPECT_TRUE(gatts_operations.values_sent.empty());

    uint16_t const enable = ble::gatt::cccd::notification_enable;
    ble::gatt::service_container::cccd_set(level.cccd, enable);
    ble::gatt::service_container::cccd_set(state.cccd, enable);

    level.write_battery_percentage(50u);        // Unchanged.
    EXPECT_TRUE(gatts_operations.values_sent.empty());

    level.write_battery_percentage(49u);
    set_state();
    set_state();                                // Unchanged.

    ASSERT_EQ(gatts_operations.values_sent.size(), 2u);
    EXPECT_EQ(gatts_operations.values_sent[0].attribute_handle, 0x0040u);
    EXPECT_EQ(gatts_operations.values_sent[0].data, (std::vector<uint8_t>{49u}));
    EXPECT_EQ(gatts_operations.values_sent[1].attribute_handle, 0x0043u);
    EXPECT_EQ(gatts_operations.values_sent[1].data.size(), 1u);
    EXPECT_EQ(state.read_battery_power_presence(), power::presence::present);

    // A level above 100 percent is set, and sent, as 100.
    level.write_battery_percentage(150u);
    EXPECT_EQ(level.read_battery_percentage(), 100u);
    ASSERT_EQ(gatts_operations.values_sent.size(), 3u);
    EXPECT_EQ(gatts_operations.values_sent[2].data, (std::vector<uint8_t>{100u}));
    level.write_battery_percentage(200u);       // Unchanged: 100.
    EXPECT_EQ(gatts_operations.values_sent.size(), 3u);

    connectable.service_container.clear();
}

TEST_F(GattsServerTest, RejectedServiceIsNotAdded)
{
    ble::gatt::service service(0x180fu, ble::gatt::attribute_type::primary_service);
    gatts_operations.add_result = std::errc::not_enough_memory;

    EXPECT_EQ(connectable.service_add(service), std::errc::not_enough_memory);
    EXPECT_TRUE(connectable.service_container.empty());
    EXPECT_EQ(service.connectable(), nullptr);

    gatts_operations.add_result = std::errc(0);
    EXPECT_EQ(connectable.service_add(service), std::errc(0));
    EXPECT_EQ(service.connectable(), &connectable);
    connectable.service_container.clear();
}

} // anonymous namespace
