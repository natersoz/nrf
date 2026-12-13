/**
 * @file ble_peripheral/ble_gap_connection.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble_gap_connection.h"
#include "logger.h"

void ble_gap_connection::connect(uint16_t                    connection_handle,
                                 ble::gap::address const&    peer_address,
                                 uint8_t                     peer_address_id)
{
    super::connect(connection_handle, peer_address, peer_address_id);

    // Request the preferred connection parameters; these are also those of
    // the PPCP characteristic.
    // BLUETOOTH SPECIFICATION Version 5.0 | Vol 3, Part C, 9.3.12 says a
    // peripheral should wait TGAP(conn_pause_peripheral), 5 seconds, after
    // connecting before requesting. The request is made at once; a central
    // may reject or defer it.
    ble::gap::operations::status const update_status =
        this->operations().connection_parameter_update_request(
            this->get_connection_handle(),
            this->get_connection_parameters());

    if (update_status != ble::gap::operations::status::success)
    {
        logger::instance().warn(
            "gap::connect: 0x%04x, connection_parameter_update_request: %u",
            this->get_connection_handle(),
            static_cast<unsigned int>(update_status));
    }

    // Encrypt the connection if the peer is bonded, otherwise pair with it.
    // The CCCDs are kept only for bonded peers.
    ble::gap::operations::status const secure_status =
        this->operations().connection_secure(this->get_connection_handle());

    if (secure_status != ble::gap::operations::status::success)
    {
        logger::instance().warn("gap::connect: 0x%04x, connection_secure: %u",
                                this->get_connection_handle(),
                                static_cast<unsigned int>(secure_status));
    }
}
