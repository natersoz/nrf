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

    if (this->rtc_observable_)
    {
        // Request the parameters after TGAP(conn_pause_peripheral).
        this->parameters_request_handle_ = connection_handle;
        uint32_t const ticks =
            this->rtc_observable_->msec_to_ticks(conn_pause_peripheral_msec);
        this->parameters_timer_.expiration_set(
            rtc_observer::expiration_type::one_shot, ticks);
        if (not this->parameters_timer_.is_attached())
        {
            this->rtc_observable_->attach(this->parameters_timer_);
        }
    }
    else
    {
        this->connection_parameters_request(connection_handle);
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

void ble_gap_connection::disconnect(uint16_t                connection_handle,
                                    ble::hci::error_code    error_code)
{
    // The timer stays attached; when it expires it then does nothing.
    this->parameters_request_handle_ = ble::gap::handle_invalid;
    super::disconnect(connection_handle, error_code);
}

void ble_gap_connection::set_rtc(rtc_observable<>& rtc_observable)
{
    this->rtc_observable_ = &rtc_observable;
}

void ble_gap_connection::connection_parameters_request(uint16_t connection_handle)
{
    // The preferred connection parameters are also those of the PPCP
    // characteristic.
    ble::gap::operations::status const status =
        this->operations().connection_parameter_update_request(
            connection_handle, this->get_connection_parameters());

    if (status != ble::gap::operations::status::success)
    {
        logger::instance().warn(
            "gap: 0x%04x, connection_parameter_update_request: %u",
            connection_handle, static_cast<unsigned int>(status));
    }
}

void ble_gap_connection::parameters_timer_expired()
{
    // The expired one-shot timer stays attached: detaching the RTC's last
    // observer stops the RTC, which is also the logger's clock.
    uint16_t const connection_handle = this->parameters_request_handle_;
    this->parameters_request_handle_ = ble::gap::handle_invalid;

    if ((connection_handle != ble::gap::handle_invalid) and
        (connection_handle == this->get_connection_handle()))
    {
        this->connection_parameters_request(connection_handle);
    }
}

void ble_gap_connection::parameters_timer::expiration_notify()
{
    this->gap_connection_.parameters_timer_expired();
}
