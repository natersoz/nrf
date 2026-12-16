/**
 * @file ble/gap_connection.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/gap_connection.h"
#include "ble/profile_connectable.h"
#include "logger.h"

namespace ble
{
namespace gap
{
    void connection::connect(uint16_t                   connection_handle,
                             ble::gap::address const&   peer_address,
                             uint8_t                    peer_address_id)
    {
        (void)peer_address;
        (void)peer_address_id;
        this->set_handle(connection_handle);
        this->negotiation_state_.clear_all_pending();
    }

    void connection::disconnect(uint16_t                connection_handle,
                                ble::hci::error_code    error_code)
    {
        (void)connection_handle;
        (void)error_code;
        this->set_handle(ble::gap::handle_invalid);
        this->negotiation_state_.clear_all_pending();

        // The service container of a GATT server holds its own services. That
        // of a client holds services discovered on the peer.
        ble::profile::connectable* const connectable = this->get_connectable();
        if (connectable and connectable->gatts.event_observer)
        {
            connectable->service_container.cccd_reset();
        }

        // An MTU requested as a client applies to this connection only.
        if (connectable and connectable->gattc.operations)
        {
            connectable->gattc.operations->mtu_size_requested_clear();
        }
    }

    void connection::phy_update_request(
        uint16_t                connection_handle,
        phy_layer_parameters    phy_rx_preferred,
        phy_layer_parameters    phy_tx_preferred)
    {
        (void)phy_rx_preferred;
        (void)phy_tx_preferred;
        operations::status const status =
            this->operations().phy_update_request(
                connection_handle,
                phy_layer_parameters::automatic,
                phy_layer_parameters::automatic);

        if (status != operations::status::success)
        {
            logger::instance().warn(
                "gap::phy_update_request: h: 0x%04x, reply failed: %u",
                connection_handle, static_cast<unsigned int>(status));
        }
    }

    void connection::link_layer_update_request(
        uint16_t connection_handle,
        uint16_t rx_length_max,
        uint16_t rx_interval_usec_max,
        uint16_t tx_length_max,
        uint16_t tx_interval_usec_max)
    {
        (void)rx_length_max;
        (void)rx_interval_usec_max;
        (void)tx_length_max;
        (void)tx_interval_usec_max;

        // Zero lengths and intervals let the BLE stack choose.
        operations::status const status =
            this->operations().link_layer_length_update_request(
                connection_handle, 0u, 0u, 0u, 0u);

        if (status != operations::status::success)
        {
            logger::instance().warn(
                "gap::link_layer_update_request: h: 0x%04x, reply failed: %u",
                connection_handle, static_cast<unsigned int>(status));
        }
    }

    void connection::connection_parameter_update_request(
        uint16_t                        connection_handle,
        connection_parameters const&    connection_parameters)
    {
        operations::status const status =
            this->operations().connection_parameter_update_request(
                connection_handle, connection_parameters);

        if (status != operations::status::success)
        {
            logger::instance().warn(
                "gap::connection_parameter_update_request: h: 0x%04x, "
                "reply failed: %u",
                connection_handle, static_cast<unsigned int>(status));
        }
    }

} // namespace gap
} // namespace ble
