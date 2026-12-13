/**
 * @file unit_tests/test_gap_connection.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#include "gtest/gtest.h"

#include "ble/gap_connection.h"

#include <set>
#include <vector>

namespace
{

/// Records the replies made to the peer's requests.
struct fake_gap_operations: public ble::gap::operations
{
    struct phy_reply    { uint16_t handle; ble::gap::phy_layer_parameters rx, tx; };
    struct length_reply { uint16_t handle, rx, rx_usec, tx, tx_usec; };

    struct conn_params_reply { uint16_t handle; ble::gap::connection_parameters params; };

    std::vector<phy_reply>          phy_replies;
    std::vector<length_reply>       length_replies;
    std::vector<conn_params_reply>  conn_params_replies;

    status connect(ble::gap::address const&,
                   ble::gap::connection_parameters const&) override {
        return status::success;
    }
    status connect_cancel() override { return status::success; }
    status disconnect(uint16_t, ble::hci::error_code) override {
        return status::success;
    }
    status connection_parameter_update_request(
        uint16_t handle, ble::gap::connection_parameters const& params) override {
        conn_params_replies.push_back(conn_params_reply{handle, params});
        return status::success;
    }
    status link_layer_length_update_request(uint16_t handle,
                                            uint16_t rx, uint16_t rx_usec,
                                            uint16_t tx, uint16_t tx_usec) override {
        length_replies.push_back(length_reply{handle, rx, rx_usec, tx, tx_usec});
        return status::success;
    }
    status phy_update_request(uint16_t handle,
                              ble::gap::phy_layer_parameters rx,
                              ble::gap::phy_layer_parameters tx) override {
        phy_replies.push_back(phy_reply{handle, rx, tx});
        return status::success;
    }
    status connection_secure(uint16_t) override { return status::success; }
    status pairing_request(uint16_t, bool,
                           ble::gap::security::pairing_request const&) override {
        return status::success;
    }
    status pairing_response(uint16_t, bool,
                            ble::gap::security::pairing_response const&) override {
        return status::success;
    }
    status security_authentication_key_response(uint16_t, uint8_t, uint8_t const*) override {
        return status::success;
    }
    status pairing_dhkey_response(uint16_t,
                                  ble::gap::security::dhkey const&) override {
        return status::success;
    }
};

using phy = ble::gap::phy_layer_parameters;

} // anonymous namespace

TEST(GapConnection, RepliesToPhyUpdateRequest)
{
    fake_gap_operations  operations;
    ble::gap::connection connection(operations);

    // Events are delivered by way of the observer interface.
    ble::gap::event_observer& observer = connection;
    observer.phy_update_request(0x0007u, phy::rate_2_Mbps, phy::rate_1_Mbps);

    ASSERT_EQ(operations.phy_replies.size(), 1u);
    EXPECT_EQ(operations.phy_replies[0].handle, 0x0007u);
    EXPECT_EQ(operations.phy_replies[0].rx, phy::automatic);
    EXPECT_EQ(operations.phy_replies[0].tx, phy::automatic);
    EXPECT_TRUE(operations.length_replies.empty());
}

TEST(GapConnection, RepliesToLinkLayerUpdateRequest)
{
    fake_gap_operations  operations;
    ble::gap::connection connection(operations);

    ble::gap::event_observer& observer = connection;
    observer.link_layer_update_request(0x0008u, 251u, 2120u, 251u, 2120u);

    ASSERT_EQ(operations.length_replies.size(), 1u);
    fake_gap_operations::length_reply const& reply = operations.length_replies[0];
    EXPECT_EQ(reply.handle,  0x0008u);
    EXPECT_EQ(reply.rx,      0u);
    EXPECT_EQ(reply.rx_usec, 0u);
    EXPECT_EQ(reply.tx,      0u);
    EXPECT_EQ(reply.tx_usec, 0u);
    EXPECT_TRUE(operations.phy_replies.empty());
}

TEST(GapConnection, AcceptsConnectionParameterUpdateRequest)
{
    fake_gap_operations  operations;
    ble::gap::connection connection(operations);

    ble::gap::connection_parameters const requested(
        ble::gap::connection_interval_msec(30),
        ble::gap::connection_interval_msec(50),
        2u,
        ble::gap::supervision_timeout_msec(6000u));

    ble::gap::event_observer& observer = connection;
    observer.connection_parameter_update_request(0x0009u, requested);

    ASSERT_EQ(operations.conn_params_replies.size(), 1u);
    fake_gap_operations::conn_params_reply const& reply =
        operations.conn_params_replies[0];
    EXPECT_EQ(reply.handle,                     0x0009u);
    EXPECT_EQ(reply.params.interval_min,        requested.interval_min);
    EXPECT_EQ(reply.params.interval_max,        requested.interval_max);
    EXPECT_EQ(reply.params.slave_latency,       requested.slave_latency);
    EXPECT_EQ(reply.params.supervision_timeout, requested.supervision_timeout);
    EXPECT_TRUE(operations.phy_replies.empty());
    EXPECT_TRUE(operations.length_replies.empty());
}

namespace
{

using negotiation_state = ble::gap::connection::negotiation_state;

/// Counts the completion notifications.
struct counting_notify: public negotiation_state::completion_notify
{
    unsigned int count = 0u;
    void notify(reason completion_reason) override {
        EXPECT_EQ(completion_reason, reason::complete);
        ++count;
    }
};

/// Records whether the negotiation timer runs.
struct timed_negotiation_state: public negotiation_state
{
    bool timer_running = false;
    void timer_start() override { timer_running = true; }
    void timer_stop()  override { timer_running = false; }
};

} // anonymous namespace

TEST(GapNegotiationState, CompletesOnceWhenTheLastUpdateClears)
{
    timed_negotiation_state state;
    counting_notify         notify;
    state.set_completion_notification(&notify);

    state.set_gap_connection_parameters_pending(true);
    state.set_gatt_mtu_exchange_pending(true);
    EXPECT_TRUE(state.is_any_update_pending());
    EXPECT_TRUE(state.timer_running);

    state.set_gatt_mtu_exchange_pending(false);
    EXPECT_EQ(notify.count, 0u);
    EXPECT_TRUE(state.timer_running);           // Parameters still pending.

    state.set_gap_connection_parameters_pending(false);
    EXPECT_EQ(notify.count, 1u);
    EXPECT_FALSE(state.is_any_update_pending());
    EXPECT_FALSE(state.timer_running);

    // Clearing what is not pending does not complete again.
    state.set_gap_connection_parameters_pending(false);
    state.set_phy_layer_update_pending(false);
    EXPECT_EQ(notify.count, 1u);
}

TEST(GapNegotiationState, ClearAllDoesNotNotify)
{
    negotiation_state state;
    counting_notify   notify;
    state.set_completion_notification(&notify);

    state.set_link_layer_update_pending(true);
    state.clear_all_pending();
    EXPECT_FALSE(state.is_any_update_pending());
    EXPECT_EQ(notify.count, 0u);
}

TEST(GapSecurity, PairingFailureValuesAreUnique)
{
    using failure = ble::gap::security::pairing_failure;
    std::set<failure> const values {
        failure::success,
        failure::passkey_entry_failed,
        failure::oob_not_available,
        failure::authentication_requirements,
        failure::confirm_value_failed,
        failure::pairing_not_supported,
        failure::encryption_key_size,
        failure::command_not_supported,
        failure::unspecified_reason,
        failure::repeated_attempts,
        failure::invalid_parameters,
        failure::dhkey_check_failed,
        failure::numeric_comparison,
        failure::br_edr_pairing_in_progress,
        failure::br_edr_key_deriv_denied,
        failure::timeout,
        failure::pdu_invalid,
        failure::failure_unknown
    };
    EXPECT_EQ(values.size(), 18u);
}
