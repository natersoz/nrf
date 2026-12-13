/**
 * @file ble/nordic_ble_gap_operations.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/nordic_ble_gap_operations.h"
#include "nordic_error.h"
#include "logger.h"

#include <ble_gap.h>
#include <ble_err.h>
#include <nrf_error.h>
#include <peer_manager.h>
#include <sdk_errors.h>

#include <algorithm>
#include <array>
#include <iterator>

namespace nordic
{

using status = ble::gap::operations::status;

/**
 * Convert the result of a softdevice or Peer Manager call to a status.
 * An error which has no status is logged and returned as unknown_error.
 * These errors can occur at run time, e.g. when the bond storage is full,
 * so they must not assert.
 */
static status status_code(uint32_t nordic_error_code)
{
    switch (nordic_error_code)
    {
    case NRF_SUCCESS:                       return status::success;
    case BLE_ERROR_INVALID_CONN_HANDLE:     return status::invalid_connection;
    case NRF_ERROR_INVALID_PARAM:           return status::invalid_parameter;
    case NRF_ERROR_NOT_SUPPORTED:           return status::invalid_parameter;
    case NRF_ERROR_INVALID_STATE:           return status::invalid_state;
    case NRF_ERROR_TIMEOUT:                 return status::smp_timeout;
    case NRF_ERROR_NO_MEM:                  return status::no_authentication_resource;
    case NRF_ERROR_BUSY:                    return status::busy;
    case NRF_ERROR_RESOURCES:               return status::no_ble_slots;
    case NRF_ERROR_FORBIDDEN:               return status::invalid_state;
    case NRF_ERROR_STORAGE_FULL:            return status::storage_full;
    default:
        logger::instance().error("gap::operations: error: 0x%04x '%s'",
                                 nordic_error_code,
                                 nordic_error_string(nordic_error_code));
        return status::unknown_error;
    }
}

int8_t ble_gap_operations::tx_power_level(int8_t target_power_dBm)
{
    int8_t const nordic_tx_power[] = { -40, -20, -16, -12, -8, -4, 0, +3, 4 };

    // tx_power_ptr points to the first Nordic Tx power >= target_power_dBm.
    int8_t const* tx_power_ptr = std::lower_bound(
        std::begin(nordic_tx_power), std::end(nordic_tx_power), target_power_dBm);

    // Request > highest nordic_tx_power[] value? truncate to highest.
    tx_power_ptr = std::min(tx_power_ptr, std::end(nordic_tx_power) - 1);

    return *tx_power_ptr;
}

status ble_gap_operations::connect(
    ble::gap::address               const&  peer_address,
    ble::gap::connection_parameters const&  connection_parameters)
{
    (void)peer_address;
    (void)connection_parameters;

    return status::unimplemented;
}

status ble_gap_operations::connect_cancel()
{
    // NRF_ERROR_INVALID_STATE: no connect attempt is in progress.
    uint32_t const error_code = sd_ble_gap_connect_cancel();
    return status_code(error_code);
}

status ble_gap_operations::disconnect(
    uint16_t             connection_handle,
    ble::hci::error_code reason)
{
    uint32_t error_code = sd_ble_gap_disconnect(connection_handle,
                                                static_cast<uint8_t>(reason));
    return status_code(error_code);
}

status ble_gap_operations::connection_parameter_update_request(
    uint16_t                                connection_handle,
    ble::gap::connection_parameters const&  connection_parameters)
{
    ble_gap_conn_params_t const conn_params = {
        .min_conn_interval  = connection_parameters.interval_min,
        .max_conn_interval  = connection_parameters.interval_max,
        .slave_latency      = connection_parameters.slave_latency,
        .conn_sup_timeout   = connection_parameters.supervision_timeout
    };

    uint32_t error_code = sd_ble_gap_conn_param_update(connection_handle,
                                                       &conn_params);
    return status_code(error_code);
}

status ble_gap_operations::link_layer_length_update_request(
    uint16_t connection_handle,
    uint16_t rx_length_max,
    uint16_t rx_interval_usec_max,
    uint16_t tx_length_max,
    uint16_t tx_interval_usec_max)
{
    // This is not Nordic specific and it does not negotiate the ATT MTU; for
    // how they differ @see ble::gap::operations. It is the link layer Data
    // Length Update procedure, which sets how large the payload of one radio
    // packet may be and how long the packet may take to send.
    //
    // sd_ble_gap_data_length_update() has two uses:
    // - To start the procedure: an LL_LENGTH_REQ is sent to the peer.
    // - To reply to the peer's request, BLE_GAP_EVT_DATA_LENGTH_UPDATE_REQUEST:
    //   an LL_LENGTH_RSP is sent. The softdevice does not reply by itself.
    // In either case the result arrives as BLE_GAP_EVT_DATA_LENGTH_UPDATE.
    //
    // A value of zero, BLE_GAP_DATA_LENGTH_AUTO, lets the softdevice choose the
    // highest value that its configuration supports. The lengths which are
    // possible are limited by the connection event length; see
    // ble_stack::set_link_count(). If a requested length is too long the call
    // fails with NRF_ERROR_RESOURCES.
    //
    // BLUETOOTH SPECIFICATION Version 5.0 | Vol 6, Part B
    // 2.4.2.21 LL_LENGTH_REQ and LL_LENGTH_RSP
    // 5.1.9 Data Length Update Procedure
    ble_gap_data_length_params_t const gap_data_length = {
        .max_tx_octets     = tx_length_max,
        .max_rx_octets     = rx_length_max,
        .max_tx_time_us    = tx_interval_usec_max,
        .max_rx_time_us    = rx_interval_usec_max
    };

    // On NRF_ERROR_RESOURCES the softdevice fills in by how much the request
    // exceeds what the connection event length allows.
    ble_gap_data_length_limitation_t gap_data_limit = {
        .tx_payload_limited_octets  = 0,
        .rx_payload_limited_octets  = 0,
        .tx_rx_time_limited_us      = 0
    };

    uint32_t const error_code = sd_ble_gap_data_length_update(connection_handle,
                                                              &gap_data_length,
                                                              &gap_data_limit);
    if (error_code == NRF_ERROR_RESOURCES)
    {
        logger::instance().warn(
            "data length update (c: 0x%04x): exceeds the event length by "
            "tx: %u, rx: %u octets, %u usec",
            connection_handle,
            gap_data_limit.tx_payload_limited_octets,
            gap_data_limit.rx_payload_limited_octets,
            gap_data_limit.tx_rx_time_limited_us);
    }
    return status_code(error_code);
}

status ble_gap_operations::phy_update_request(
    uint16_t                        connection_handle,
    ble::gap::phy_layer_parameters  phy_rx,
    ble::gap::phy_layer_parameters  phy_tx)
{
    ble_gap_phys_t gap_phy = {
        .tx_phys = static_cast<uint8_t>(phy_tx),
        .rx_phys = static_cast<uint8_t>(phy_rx)
    };

    uint32_t error_code = sd_ble_gap_phy_update(connection_handle, &gap_phy);
    return status_code(error_code);
}

status ble_gap_operations::connection_secure(uint16_t connection_handle)
{
    // Do not replace the keys of a bonded peer.
    bool const force_repairing = false;

    uint32_t const error_code = pm_conn_secure(connection_handle,
                                               force_repairing);
    switch (error_code)
    {
    case NRF_ERROR_NOT_FOUND:       // The security parameters are not set.
    case NRF_ERROR_INVALID_DATA:    // The peer is bonded without a usable key.
        return status::invalid_state;
    default:
        return status_code(error_code);
    }
}

// The Peer Manager owns the Security Manager procedures: it starts pairing
// for pm_conn_secure() and answers the peer's BLE_GAP_EVT_SEC_PARAMS_REQUEST
// with the parameters set by ble_peer_init(), keeping the keys of bonded
// peers. Calling sd_ble_gap_authenticate() or sd_ble_gap_sec_params_reply()
// here as well would conflict with it; use connection_secure().
status ble_gap_operations::pairing_request(
    uint16_t                                    connection_handle,
    bool                                        create_bond,
    ble::gap::security::pairing_request const&  pairing_request)
{
    (void)connection_handle;
    (void)create_bond;
    (void)pairing_request;
    return status::unimplemented;
}

status ble_gap_operations::pairing_response(
    uint16_t                                    connection_handle,
    bool                                        create_bond,
    ble::gap::security::pairing_response const& pairing_response)
{
    (void)connection_handle;
    (void)create_bond;
    (void)pairing_response;
    return status::unimplemented;
}

status ble_gap_operations::security_authentication_key_response(
    uint16_t        connection_handle,
    uint8_t         key_type,
    uint8_t const*  key_data)
{
    uint32_t error_code = sd_ble_gap_auth_key_reply(connection_handle,
                                                    key_type,
                                                    key_data);
    return status_code(error_code);
}

status ble_gap_operations::pairing_dhkey_response(
    uint16_t                         connection_handle,
    ble::gap::security::dhkey const& dhkey)
{
    ble_gap_lesc_dhkey_t lesc_dhkey;
    // std::size() of a local's member is not a constant expression; sizeof is.
    static_assert(sizeof(lesc_dhkey.key) ==
                  std::tuple_size<ble::gap::security::dhkey>::value);
    std::copy(std::begin(dhkey), std::end(dhkey), lesc_dhkey.key);

    uint32_t error_code = sd_ble_gap_lesc_dhkey_reply(
        connection_handle,
        &lesc_dhkey);

    return status_code(error_code);
}

} // namespace nordic
