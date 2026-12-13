/**
 * @file ble/gap_connection.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/att.h"
#include "ble/gap_types.h"
#include "ble/gap_connection_parameters.h"
#include "ble/gap_event_observer.h"
#include "ble/gap_operations.h"
#include "ble/profile_connectable_accessor.h"

namespace ble
{
namespace gap
{

/**
 * @class ble::gap::connection
 * Tie together the gap::event_observer (inheritance) and
 * gap_operations (aggregation).
 */
class connection: public ble::gap::event_observer,
                  public ble::profile::connectable_accessor
{
public:
    class negotiation_state
    {
    public:
        /**
         * @interface completion_notify
         * The abstract class for which negotiation_state completion
         * notifications are performed.
         */
        struct completion_notify
        {
            enum class reason
            {
                complete,
                timeout         ///< @todo not yet implemented.
            };

            virtual ~completion_notify()                            = default;

            completion_notify()                                     = default;
            completion_notify(completion_notify const&)             = delete;
            completion_notify(completion_notify &&)                 = delete;
            completion_notify& operator=(completion_notify const&)  = delete;
            completion_notify& operator=(completion_notify&&)       = delete;

            /**
             * When all pending GAP negotiation transactions complete this
             * notification method will be called.
             *
             * @param completion_reason Either normal completion or timeout.
             */
            virtual void notify(enum reason completion_reason) = 0;
        };

        virtual ~negotiation_state()                           = default;

        negotiation_state(negotiation_state const&)            = delete;
        negotiation_state(negotiation_state &&)                = delete;
        negotiation_state& operator=(negotiation_state const&) = delete;
        negotiation_state& operator=(negotiation_state&&)      = delete;

        negotiation_state();

        bool is_any_update_pending() const;
        void clear_all_pending();

        bool is_gatt_mtu_exchange_pending() const;
        bool is_gap_connection_parameters_pending() const;
        bool is_link_layer_update_pending() const;
        bool is_phy_layer_update_pending() const;

        void set_gatt_mtu_exchange_pending(bool is_pending);
        void set_gap_connection_parameters_pending(bool is_pending);
        void set_link_layer_update_pending(bool is_pending);
        void set_phy_layer_update_pending(bool is_pending);

        void set_completion_notification(completion_notify* notify);

    protected:
        /**
         * Set one pending flag. The timer starts when an update becomes
         * pending and stops when the last pending update clears, upon which
         * the completion notification is made.
         */
        void set_pending(bool& pending_flag, bool is_pending, char const* name);

        /**
         * @todo The negotiation timeout is not yet implemented: these do
         * nothing and completion_notify::reason::timeout is never notified.
         * A peer which never answers leaves the negotiation pending.
         */
        virtual void timer_start() {}
        virtual void timer_stop() {}

    private:
        bool                gatt_mtu_exchange_pending_;
        bool                gap_connection_parameters_update_pending_;
        bool                link_layer_update_pending_;
        bool                phy_layer_update_pending_;
        completion_notify*  completion_notification_;

        friend class connection;
    };

    virtual ~connection()                       = default;

    connection()                                = delete;
    connection(connection const&)               = delete;
    connection(connection &&)                   = delete;
    connection& operator=(connection const&)    = delete;
    connection& operator=(connection&&)         = delete;

    /** Constructor which uses the default connection parameters. */
    explicit connection(ble::gap::operations& gap_operations):
        super(),
        handle_(handle_invalid),
        operations_(gap_operations),
        connection_parameters_(),
        negotiation_state_()
    {}

    /** Constructor which specifies the connection parameters. */
    connection(ble::gap::operations&                    gap_operations,
               ble::gap::connection_parameters const&   connection_parameters):
        super(),
        handle_(handle_invalid),
        operations_(gap_operations),
        connection_parameters_(connection_parameters),
        negotiation_state_()
    {}

    ble::gap::operations& operations() {
        return this->operations_;
    }

    ble::gap::operations const& operations() const {
        return this->operations_;
    }

    uint16_t get_connection_handle() const { return this->handle_; }
    /// @return The role of the local device; which connections this can accept.
    virtual connection_role get_role() const { return connection_role::any; }

    bool is_connected() const { return (this->handle_ != gap::handle_invalid); }

    /**
     * @return The preferred connection parameters: those requested of the
     * peer. These are not updated when a connection parameter update
     * completes, so they may differ from those in effect.
     */
    connection_parameters const& get_connection_parameters() const {
        return this->connection_parameters_;
    }

    /// Set the preferred connection parameters.
    void set_connection_parameters(connection_parameters const& parameters) {
        this->connection_parameters_ = parameters;
    }

    negotiation_state const& get_negotiation_state() const {
        return this->negotiation_state_;
    }

    negotiation_state& get_negotiation_state() {
        return this->negotiation_state_;
    }

protected:
    void set_handle(uint16_t handle) { this->handle_ = handle; }

    /**
     * @note This method overrides ble::gap::event_observer::connect()
     * with the default behavior of setting this class's connection handle
     * and clearing the negotiation state.
     * A central connects with ble::gap::scanning::connect(), since connecting
     * involves scanning for the peer.
     *
     * @param connection_handle The connection handle of the new connection.
     * @param peer_address      The peer address to which we connected.
     * @param peer_address_id   A nordic index into nordic's stored addresses.
     *
     * @todo remove peer_address_id - this is Nordic specific.
     */
    void connect(uint16_t                   connection_handle,
                 ble::gap::address const&   peer_address,
                 uint8_t                    peer_address_id) override;

    /**
     * @note This method overrides ble::gap::event_observer::disconnect()
     * with the default behavior of invalidating the connection handle,
     * clearing the negotiation state and, for a GATT server, the CCCDs.
     * A client wishing to disconnect would call this->operations_.disconnect();
     *
     * @param connection_handle The connection that was disconnected.
     * @param error_code        The reason for disconnection.
     */
    void disconnect(uint16_t                connection_handle,
                    ble::hci::error_code    error_code) override;

    /**
     * The peer's request must be answered, otherwise the link layer procedure
     * times out and the connection is lost. By default reply with the PHY
     * which the BLE stack chooses. An override must reply by calling
     * operations().phy_update_request().
     */
    void phy_update_request(uint16_t                connection_handle,
                            phy_layer_parameters    phy_rx_preferred,
                            phy_layer_parameters    phy_tx_preferred) override;

    /**
     * The peer's request must be answered, as for phy_update_request().
     * By default reply with the lengths which the BLE stack chooses. An
     * override must reply by calling
     * operations().link_layer_length_update_request().
     */
    void link_layer_update_request(uint16_t connection_handle,
                                   uint16_t rx_length_max,
                                   uint16_t rx_interval_usec_max,
                                   uint16_t tx_length_max,
                                   uint16_t tx_interval_usec_max) override;

    /**
     * A peripheral requests connection parameters from the central; only a
     * central receives the request. The request must be answered, otherwise
     * the peripheral's request times out after 30 seconds and the peripheral
     * may disconnect. By default accept the parameters requested. An override
     * must reply by calling operations().connection_parameter_update_request().
     *
     * BLUETOOTH SPECIFICATION Version 5.0 | Vol 3, Part A
     * 4.20 Connection Parameter Update Request
     */
    void connection_parameter_update_request(
        uint16_t                        connection_handle,
        connection_parameters const&    connection_parameters) override;

private:
    using super = ble::gap::event_observer;

    uint16_t                        handle_;
    ble::gap::operations&           operations_;
    ble::gap::connection_parameters connection_parameters_;
    negotiation_state               negotiation_state_;
};

} // namespace gap
} // namespace ble
