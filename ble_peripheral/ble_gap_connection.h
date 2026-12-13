/**
 * @file ble_peripheral/ble_gap_connection.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/peripheral_connection.h"
#include "rtc_observer.h"

#include <cstdint>

/**
 * The nrf/ble_peripheral GAP connection. Upon connecting it secures the
 * connection and, after TGAP(conn_pause_peripheral), requests the preferred
 * connection parameters. The other GAP events take the default behavior of
 * ble::gap::peripheral_connection; ble::gap::event_logger logs them.
 */
class ble_gap_connection: public ble::gap::peripheral_connection
{
private:
    using super = ble::gap::peripheral_connection;

public:
    virtual ~ble_gap_connection() override                    = default;

    ble_gap_connection()                                      = delete;
    ble_gap_connection(ble_gap_connection const&)             = delete;
    ble_gap_connection(ble_gap_connection &&)                 = delete;
    ble_gap_connection& operator=(ble_gap_connection const&)  = delete;
    ble_gap_connection& operator=(ble_gap_connection&&)       = delete;

    /**
     * @param operations     The GAP operations of the BLE stack.
     * @param advertising    Restarted when the connection is dropped.
     * @param connect_params The preferred connection parameters, requested
     *                       of the central after conn_pause_peripheral_msec.
     */
    ble_gap_connection(
        ble::gap::operations&                   operations,
        ble::gap::advertising&                  advertising,
        ble::gap::connection_parameters const&  connect_params)
        : super(operations, advertising, connect_params),
          rtc_observable_(nullptr),
          parameters_timer_(*this),
          parameters_request_handle_(ble::gap::handle_invalid)
    {
    }

    /**
     * Set the RTC which times the connection parameters request.
     * Without it the request is made upon connecting.
     */
    void set_rtc(rtc_observable<>& rtc_observable);

    /**
     * BLUETOOTH SPECIFICATION Version 5.0 | Vol 3, Part C, 9.3.12.2:
     * a peripheral should not request a connection parameter update within
     * TGAP(conn_pause_peripheral), 5 seconds, of the connection.
     */
    static constexpr uint32_t const conn_pause_peripheral_msec = 5000u;

protected:
    /**
     * A new connection has been established: secure the connection and
     * start the timer which requests the preferred connection parameters.
     *
     * @param connection_handle The new connection handle.
     * @param peer_address      The peer address of the associated device.
     * @param peer_address_id   Nordic specific: index into the device
     *                          identities list when the peer uses privacy.
     */
    void connect(
        uint16_t                    connection_handle,
        ble::gap::address const&    peer_address,
        uint8_t                     peer_address_id
        ) override;

    /// A pending connection parameters request is dropped.
    void disconnect(
        uint16_t                    connection_handle,
        ble::hci::error_code        error_code
        ) override;

private:
    /// A one-shot RTC observer which makes the delayed request.
    class parameters_timer: public rtc_observer
    {
    public:
        explicit parameters_timer(ble_gap_connection& gap_connection)
            : rtc_observer(), gap_connection_(gap_connection) {}

    private:
        void expiration_notify() override;
        ble_gap_connection& gap_connection_;
    };

    /// Request the preferred connection parameters of the connection.
    void connection_parameters_request(uint16_t connection_handle);

    /// Called by the parameters_timer, in the RTC interrupt context.
    void parameters_timer_expired();

    rtc_observable<>*   rtc_observable_;
    parameters_timer    parameters_timer_;

    /**
     * The connection whose parameters request is pending, or handle_invalid.
     * Set by connect() and cleared by disconnect(), in the BLE event context;
     * read by parameters_timer_expired() in the RTC interrupt context.
     * The timer is attached by the first connect() and never detached:
     * detaching the RTC's last observer would stop the RTC, which is also
     * the logger's clock. Nor do the BLE events then alter the RTC observer
     * lists while the RTC interrupt may be traversing them. An expired
     * one-shot timer does nothing until connect() restarts it.
     */
    uint16_t volatile   parameters_request_handle_;
};
