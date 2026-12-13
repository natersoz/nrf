/**
 * @file ble/gap_operations.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/gap_types.h"
#include "ble/hci_error_codes.h"

namespace ble
{
namespace gap
{

/**
 * @interface ble::gap::operations
 *
 * A generic BLE set of GAP commands for sending GAP requests and responses.
 * This is a pure virtual interface intended to be overridden by a
 * specific silicon vendor implementation; like Nordic's softdevice.
 *
 * The class pairs with the ble::gap::event_observer within the context of a
 * ble::gap::connection to create a command/response structure for handling
 * the BLE GAP.
 */
class operations
{
public:
    enum class status
    {
        success = 0,

        /// The connection handle supplied is invalid.
        invalid_connection,

        /// A parameter value supplied is invalid.
        invalid_parameter,

        /// The operation was attempted within an invalid state.
        invalid_state,

        /// Security Manager protocol timeout.
        smp_timeout,

        /// The number of authentication resources running simultaneously
        /// has been depleted.
        no_authentication_resource,

        busy,
        no_ble_slots,

        /// There is no space left to store the keys of a new bonded peer.
        storage_full,

        unimplemented,
        unknown_error
    };

    virtual ~operations()                     = default;

    operations()                              = default;
    operations(operations const&)             = delete;
    operations(operations &&)                 = delete;
    operations& operator=(operations const&)  = delete;
    operations& operator=(operations&&)       = delete;

    /**
     * Connect to a peer. A BLE stack which connects while scanning may not
     * implement this and return status::unimplemented;
     * @see ble::gap::scanning::connect().
     */
    virtual status connect(
        ble::gap::address               const&  peer_address,
        ble::gap::connection_parameters const&  connection_parameters) = 0;

    /// Cancel a connect attempt which has not yet connected.
    virtual status connect_cancel() = 0;

    virtual status disconnect(uint16_t              connection_handle,
                              ble::hci::error_code  reason) = 0;

    /**
     * BLUETOOTH SPECIFICATION Version 5.0 | Vol 3, Part A
     * Figure 4.22: Connection Parameters Update Request Packet
     *
     * A central sets the connection parameters; a peripheral requests them
     * from the central. In a central this also replies to
     * gap::event_observer::connection_parameter_update_request(), accepting
     * the parameters given.
     */
    virtual status connection_parameter_update_request(
        uint16_t                        connection_handle,
        connection_parameters const&    connection_parameters) = 0;

    /**
     * BLUETOOTH SPECIFICATION Version 5.0 | Vol 6, Part B
     * 2.4.2.21 LL_LENGTH_REQ and LL_LENGTH_RSP
     * Figure 2.40: CtrData field of the LL_LENGTH_REQ and LL_LENGTH_RSP PDUs
     * Table 4.3: Valid ranges for data PDU length management parameters
     *
     * 5.1.9 Data Length Update Procedure
     * Central or Peripheral can initiate the Data Length update procedure
     * once connected.
     *
     * @note This differs from the ATT MTU exchange; each is negotiated
     * separately and neither changes the other.
     * - The data length is the link layer payload of one radio packet:
     *   27 octets by default, up to 251. It is set for each direction.
     * - The ATT MTU is the largest ATT PDU: 23 octets by default. It is one
     *   value for both directions, requested by the GATT client.
     * An ATT PDU is sent with a 4 octet L2CAP header and is split into as many
     * link layer packets as are needed. A PDU of (data length - 4) octets fits
     * within one packet: 23 for a data length of 27, 247 for 251.
     *
     * A value of zero lets the BLE stack choose. This also replies to
     * gap::event_observer::link_layer_update_request().
     */
    virtual status link_layer_length_update_request(
        uint16_t connection_handle,
        uint16_t rx_length_max,
        uint16_t rx_interval_usec_max,
        uint16_t tx_length_max,
        uint16_t tx_interval_usec_max) = 0;

    /**
     * BLUETOOTH SPECIFICATION Version 5.0 | Vol 6, Part B
     * 2.4.2.22 LL_PHY_REQ and LL_PHY_RSP
     * Figure 2.41: CtrData field of the LL_PHY_REQ and LL_PHY_RSP PDUs
     *
     * This also replies to gap::event_observer::phy_update_request().
     */
    virtual status phy_update_request(
        uint16_t                connection_handle,
        phy_layer_parameters    phy_rx,
        phy_layer_parameters    phy_tx) = 0;

    /**
     * Secure the connection using the security parameters of the BLE stack.
     * If the peer is bonded the link is encrypted with the stored keys;
     * otherwise the devices pair.
     *
     * A peripheral sends a security request. The central starts the procedure
     * and may ignore the request. Success means only that the procedure was
     * requested; the result is reported by
     * gap::event_observer::connection_security_update().
     *
     * BLUETOOTH SPECIFICATION Version 5.0 | Vol 3, Part H
     * 2.4.6 Slave Security Request
     *
     * @retval status::invalid_state The BLE stack security is not initialized
     * or the stored keys of the peer are not usable.
     */
    virtual status connection_secure(uint16_t connection_handle) = 0;

    /**
     * Start pairing: send a pairing request to the peer.
     *
     * BLUETOOTH SPECIFICATION Version 5.0 | Vol 3, Part H
     * 3.5.1 Pairing Request
     *
     * @note A BLE stack which manages security itself may not implement this
     * and return status::unimplemented; use connection_secure().
     */
    virtual status pairing_request(
        uint16_t                         connection_handle,
        bool                             create_bond,
        security::pairing_request const& pairing_request) = 0;

    /**
     * @see Bluetooth Core Specification 5.0, Volume 3, Part H
     * 3.5.2 Pairing Response
     *
     * Reply to the peer's pairing request.
     * @note A BLE stack which manages security itself may not implement this
     * and return status::unimplemented.
     */
    virtual status pairing_response(
        uint16_t                          connection_handle,
        bool                              create_bond,
        security::pairing_response const& pairing_response) = 0;

    /**
     * Nordic: send reply to a @ref BLE_GAP_EVT_AUTH_KEY_REQUEST or a
     * @ref BLE_GAP_EVT_PASSKEY_DISPLAY
     *
     * keytype:                         key_data
     * BLE_GAP_AUTH_KEY_TYPE_PASSKEY:   6 ASCII digits ['0':'9']
     * BLE_GAP_AUTH_KEY_TYPE_OOB:       16-byte OOB, little endian.
     *
     * @param connection_handle The connection.
     * @param key_type          The type of key_data.
     * @param key_data          The key; not modified.
     */
    virtual status security_authentication_key_response(
        uint16_t        connection_handle,
        uint8_t         key_type,
        uint8_t const*  key_data) = 0;

    /**
     * BLUETOOTH SPECIFICATION Version 5.0 | Vol 3, Part H page 2348
     * 3.5.7 Pairing DHKey Check
     *
     * This message is used to transmit the 128-bit DHKey Check values (Ea/Eb)
     * generated using f6. This message is used by both initiator and responder.
     * This PDU is only used for LE Secure Connections.
     *
     * Nordic sd_ble_gap_lesc_dhkey_reply
     */
    virtual status pairing_dhkey_response(
        uint16_t               connection_handle,
        security::dhkey const& dhkey) = 0;
};

} // namespace gap
} // namespace ble

