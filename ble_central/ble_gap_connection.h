/**
 * @file ble_central/ble_gap_connection.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/central_connection.h"
#include "ble/gap_address_table.h"
#include "ble/gattc_service_builder.h"
#include "rtc.h"

#include <cstddef>
#include <cstdint>

class ble_gap_connection;

class service_discovery_complete:
    public ble::gattc::service_builder::completion_notify
{
private:
    using super = ble::gattc::service_builder::completion_notify;
    ble_gap_connection* ble_gap_connection_;

public:
    explicit service_discovery_complete(ble_gap_connection* gap_connection):
        super(),
        ble_gap_connection_(gap_connection)
    {
    }

    /** Service discovery completion */
    void notify(ble::att::error_code error) override;
};

/**
 * The nrf/ble_central GAP connection. It connects to the peripheral named
 * "periph", negotiates the connection, discovers its services and enables
 * the ADC samples notifications. The other GAP events take the default
 * behavior of ble::gap::central_connection; ble::gap::event_logger logs them.
 */
class ble_gap_connection: public ble::gap::central_connection
{
private:
    using super = ble::gap::central_connection;

    class negotiation_complete: public negotiation_state::completion_notify
    {
    private:
        using super = negotiation_state::completion_notify;
        ble_gap_connection* ble_gap_connection_;

    public:
        virtual ~negotiation_complete() override = default;
        using super::super;

        explicit negotiation_complete(ble_gap_connection* gap_connection):
            negotiation_state::completion_notify(),
            ble_gap_connection_(gap_connection)
        {
        }

        virtual void notify(enum reason completion_reason) override;
    };

public:
    virtual ~ble_gap_connection() override                    = default;

    ble_gap_connection()                                      = delete;
    ble_gap_connection(ble_gap_connection const&)             = delete;
    ble_gap_connection(ble_gap_connection &&)                 = delete;
    ble_gap_connection& operator=(ble_gap_connection const&)  = delete;
    ble_gap_connection& operator=(ble_gap_connection&&)       = delete;

    /**
     * @param operations  The GAP operations of the BLE stack.
     * @param scanning    The GAP scanning of the BLE stack.
     * @param conn_params The preferred connection parameters.
     * @param mtu_size    The MTU size requested on connection.
     * @param rtc         The real time clock which times scanned devices;
     *                    the same clock which time stamps the log.
     */
    ble_gap_connection(ble::gap::operations&                  operations,
                       ble::gap::scanning&                    scanning,
                       ble::gap::connection_parameters const& conn_params,
                       ble::att::length_t                     mtu_size,
                       rtc&                                   rtc);

    /**
     * Service discovery has completed: enable the ADC samples notifications
     * by writing its CCCD. If discovery failed, or the characteristic or its
     * CCCD is not found, disconnect; scanning then restarts and the next
     * connection retries.
     *
     * @param error ble::att::error_code::success if discovery succeeded.
     */
    void services_discovered(ble::att::error_code error);

    /**
     * A GATT client procedure has completed. If the MTU exchange request was
     * refused as busy, send it now.
     * On connection with a bonded peer the Nordic peer manager reads the
     * peer's Central Address Resolution characteristic; the MTU exchange
     * request made on connection is refused while that read is in progress.
     */
    void gattc_procedure_complete();

    /**
     * Disconnect so that scanning restarts and the next connection retries.
     * Called when the ADC samples notifications cannot be enabled.
     */
    void disconnect_to_retry();

protected:
    /**
     * A new connection has been established.
     *
     * @param connection_handle  The new connection handle.
     * @param peer_address      The peer address of the associated device.
     * @param peer_address_id   Nordic specific: index into the device
     *                          identities list when the peer uses privacy.
     */
    void connect(
        uint16_t                    connection_handle,
        ble::gap::address const&    peer_address,
        uint8_t                     peer_address_id
        ) override;

    /**
     * A conection has been dropped.
     *
     * @param connection_handle The connection handle that was disconnected.
     * @param error_code       The HCI error code indicating why the connection
     *                         dropped.
     */
    void disconnect(
        uint16_t                connection_handle,
        ble::hci::error_code    error_code
        ) override;

    /**
     * The connection has timed out.
     *
     * @param connection_handle The peer's connection handle.
     * @param reason See @enum timeout_reason.
     */
    void timeout_expiration(
        uint16_t                    connection_handle,
        ble::gap::timeout_reason    reason
    ) override;

    /**
     * A request from the peer for updating the conection parameters.
     *
     * @param connection_parameters The newly requested connection setting.
     */
    void connection_parameter_update(
        uint16_t                                connection_handle,
        ble::gap::connection_parameters const&  connection_parameters
        ) override;

    /**
     * When in the central role, report that advertising data has been received.
     *
     * @param connection_handle The connection handle identifying the peer.
     * @param peer_address     The peer's address if it can be resolved.
     * @param direct_address   When the peer address is unresolvable.
     * @param rssi_dBm         The RSSI value in dBm.
     * @param scan_response    true if the data payload is the result of a
     *                         scan/response. false if it is advertising data.
     * @param data             The advertising or scan/response data pointer.
     * @param data_length      The advertising or scan/response data length
     *                         in bytes.
     */
    void advertising_report(
        uint16_t                    connection_handle,
        ble::gap::address const&    peer_address,
        ble::gap::address const&    direct_address,
        int8_t                      rssi_dBm,
        bool                        scan_response,
        void const*                 data,
        uint8_t                     data_length
        ) override;

private:
    void exchange_mtu_request();

    /// @return The time since the device started, in milliseconds.
    uint32_t time_msec() const;

    /**
     * Log an advertising report from a device not seen since scanning
     * started; the report includes the device's name if it has one.
     */
    void log_advertising_report(ble::gap::address const&    peer_address,
                                int8_t                      rssi_dBm,
                                bool                        scan_response,
                                void const*                 data,
                                uint8_t                     data_length);

    /**
     * The number of scanned devices remembered. An advertising report is
     * logged when its device is not in the table; once the table is full the
     * device seen least recently is forgotten.
     */
    static constexpr std::size_t const scanned_device_count = 32u;

    ble::att::length_t          mtu_size_;
    rtc&                        rtc_;
    ble::gap::address_table<scanned_device_count> scanned_devices_;
    /// true if the peer was bonded when the connection was made.
    bool                        peer_is_bonded_;
    /// true if the MTU exchange request was refused as busy; retry it.
    bool                        mtu_exchange_deferred_;
    negotiation_complete        negotiation_complete_;
    service_discovery_complete  service_discovery_complete_;
};
