/**
 * @file ble_peripheral/ble_gap_connection.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/peripheral_connection.h"

/**
 * The nrf/ble_peripheral GAP connection. Upon connecting it requests the
 * preferred connection parameters and secures the connection. The other GAP
 * events take the default behavior of ble::gap::peripheral_connection;
 * ble::gap::event_logger logs them.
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
     *                       of the central upon connecting.
     */
    ble_gap_connection(
        ble::gap::operations&                   operations,
        ble::gap::advertising&                  advertising,
        ble::gap::connection_parameters const&  connect_params)
        : super(operations, advertising, connect_params)
    {
    }

protected:
    /**
     * A new connection has been established: request the preferred
     * connection parameters and secure the connection.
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
};
