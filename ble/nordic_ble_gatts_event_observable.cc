/**
 * @file nordic_ble_gatts_event_observable.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Provide attachment and notifications for the ble::gatts::event_observer class
 * into the Nordic BLE observables.
 */

#include "ble/nordic_ble_event_observer.h"
#include "ble/gatts_event_observer.h"
#include "ble/nordic_ble_peer.h"
#include "ble/att.h"

#include "ble_gatt.h"                       // Nordic softdevice header
#include "logger.h"

#include <cstring>

namespace nordic
{

ble::att::op_code nordic_write_type_opcode(uint8_t write_type)
{
    switch (write_type)
    {
    case BLE_GATTS_OP_WRITE_REQ:                return ble::att::op_code::write_request;
    case BLE_GATTS_OP_WRITE_CMD:                return ble::att::op_code::write_command;
    case BLE_GATTS_OP_SIGN_WRITE_CMD:           return ble::att::op_code::write_signed_command;
    case BLE_GATTS_OP_PREP_WRITE_REQ:           return ble::att::op_code::write_prepare_request;
    case BLE_GATTS_OP_EXEC_WRITE_REQ_CANCEL:    return ble::att::op_code::write_execute_request;
    case BLE_GATTS_OP_EXEC_WRITE_REQ_NOW:       return ble::att::op_code::write_execute_request;
    default:
        break;
    }

    logger::instance().error("unhandled nordic write type: %u", write_type);
    return static_cast<ble::att::op_code>(0u);
}

/**
 * BLE_GATTS_EVT_SYS_ATTR_MISSING
 * A system attribute, such as a CCCD, was accessed prior to its value being
 * set for the connection. The values are those saved for a bonded peer, or
 * none for any other.
 *
 * The Nordic peer manager also receives this event, prior to this function,
 * and sets the values for both kinds of peer. Setting them again would clear
 * those which it restored. Therefore only set them, to none, when the peer
 * manager is not in use.
 *
 * @see github issue #7.
 */
static void handle_system_attribute_missing(uint16_t connection_handle,
                                            uint8_t  hint)
{
    (void)hint;

    if (ble_peer_is_initialized())
    {
        return;
    }

    uint32_t const error_code =
        sd_ble_gatts_sys_attr_set(connection_handle, nullptr, 0u, 0u);

    if (error_code != NRF_SUCCESS)
    {
        // This is not fatal. The connection may already have been lost.
        logger::instance().error(
            "GATTS system_attribute_missing: sd_ble_gatts_sys_attr_set(c: 0x%04x) "
            "failed: 0x%04x", connection_handle, error_code);
    }
}

/**
 * Deny a read or write authorization request. The peer must be answered,
 * otherwise its ATT request times out and the connection is lost.
 */
static void authorization_deny(uint16_t connection_handle, uint8_t type)
{
    ble_gatts_rw_authorize_reply_params_t reply;
    memset(&reply, 0, sizeof(reply));

    reply.type = type;
    if (type == BLE_GATTS_AUTHORIZE_TYPE_READ)
    {
        reply.params.read.gatt_status = BLE_GATT_STATUS_ATTERR_INSUF_AUTHORIZATION;
    }
    else
    {
        reply.params.write.gatt_status = BLE_GATT_STATUS_ATTERR_INSUF_AUTHORIZATION;
    }

    uint32_t const error_code =
        sd_ble_gatts_rw_authorize_reply(connection_handle, &reply);

    if (error_code != NRF_SUCCESS)
    {
        logger::instance().error(
            "sd_ble_gatts_rw_authorize_reply(c: 0x%04x) failed: 0x%04x",
            connection_handle, error_code);
    }
}

void ble_gatts_event_notify(ble::gatts::event_observer&     observer,
                            enum BLE_GATTS_EVTS             event_type,
                            ble_gatts_evt_t const&          event_data)
{
    logger &logger = logger::instance();

    switch (event_type)
    {
    case BLE_GATTS_EVT_WRITE:
        // Write operation performed.
        // See @ref ble_gatts_evt_write_t.
        logger::instance().debug(
            "GATTS write: c: 0x%04x, h: 0x%04x, u: 0x%04x, o: %u, ar: %u, off: %u, len: %u",
             event_data.conn_handle,
             event_data.params.write.handle,
             event_data.params.write.uuid.uuid,
             nordic_write_type_opcode(event_data.params.write.op),
             bool(event_data.params.write.auth_required),
             event_data.params.write.offset,
             event_data.params.write.len);

        if (event_data.params.write.op == BLE_GATTS_OP_EXEC_WRITE_REQ_CANCEL)
        {
            observer.write_cancel(
                event_data.conn_handle,
                event_data.params.write.handle,
                nordic_write_type_opcode(event_data.params.write.op),
                bool(event_data.params.write.auth_required),
                event_data.params.write.offset,
                event_data.params.write.len,
                event_data.params.write.data);
        }
        else if ((event_data.params.write.op == BLE_GATTS_OP_PREP_WRITE_REQ) ||
                 (event_data.params.write.op == BLE_GATTS_OP_EXEC_WRITE_REQ_NOW))
        {
            // Prepared writes are not supported. Do not write the data: it must
            // wait for the execute request, and may yet be cancelled.
            logger::instance().warn(
                "GATTS prepared write ignored: c: 0x%04x, h: 0x%04x, op: %u",
                event_data.conn_handle,
                event_data.params.write.handle,
                event_data.params.write.op);
        }
        else
        {
            observer.write(
                event_data.conn_handle,
                event_data.params.write.handle,
                nordic_write_type_opcode(event_data.params.write.op),
                bool(event_data.params.write.auth_required),
                event_data.params.write.offset,
                event_data.params.write.len,
                event_data.params.write.data);
        }
        break;

    case BLE_GATTS_EVT_RW_AUTHORIZE_REQUEST:
        // Reply with @ref sd_ble_gatts_rw_authorize_reply.
        if (event_data.params.authorize_request.type == BLE_GATTS_AUTHORIZE_TYPE_READ)
        {
            logger::instance().debug(
                "GATTS rd_ar: c: 0x%04x, h: 0x%04x, u: 0x%04x, o: %u",
                event_data.conn_handle,
                event_data.params.authorize_request.request.read.handle,
                event_data.params.authorize_request.request.read.uuid.uuid,
                event_data.params.authorize_request.request.read.offset);

            observer.read_authorization_request(
                event_data.conn_handle,
                event_data.params.authorize_request.request.read.handle,
                event_data.params.authorize_request.request.read.offset);
        }
        else if (event_data.params.authorize_request.type == BLE_GATTS_AUTHORIZE_TYPE_WRITE)
        {
            logger::instance().debug(
                "GATTS wr_ar: c: 0x%04x, h: 0x%04x, u: 0x%04x, o: %u, ar: %u, off: %u, len: %u",
                event_data.conn_handle,
                event_data.params.authorize_request.request.write.handle,
                event_data.params.authorize_request.request.write.uuid.uuid,
                nordic_write_type_opcode(event_data.params.authorize_request.request.write.op),
                bool(event_data.params.authorize_request.request.write.auth_required),
                event_data.params.authorize_request.request.write.offset,
                event_data.params.authorize_request.request.write.len);

            observer.write_authorization_request(
                event_data.conn_handle,
                event_data.params.authorize_request.request.write.handle,
                nordic_write_type_opcode(event_data.params.authorize_request.request.write.op),
                bool(event_data.params.authorize_request.request.write.auth_required),
                event_data.params.authorize_request.request.write.offset,
                event_data.params.authorize_request.request.write.len,
                event_data.params.authorize_request.request.write.data);
        }
        else
        {
            logger.error("invalid authorization request type: %u",
                         event_data.params.authorize_request.type);
        }
        break;

    case BLE_GATTS_EVT_SYS_ATTR_MISSING:
        // Note: This is a Nordic specific GATTS operation and not part of
        // the Bluetooth Core specification. Handle it within this module.
        // See comments in handle_system_attribute_missing();
        logger::instance().debug(
            "BLE_GATTS_EVT_SYS_ATTR_MISSING: c: 0x%04x, hint: 0x%02x",
            event_data.conn_handle,
            event_data.params.sys_attr_missing.hint);

        handle_system_attribute_missing(
            event_data.conn_handle,
            event_data.params.sys_attr_missing.hint);
        break;

    case BLE_GATTS_EVT_HVC:
        // Handle Value Confirmation.
        logger::instance().debug(
            "GATTS handle value confirmation: c: 0x%04x, h: 0x%04x",
            event_data.conn_handle,
            event_data.params.hvc.handle);

        observer.handle_value_confirmation(
            event_data.conn_handle,
            event_data.params.hvc.handle);
        break;

    case BLE_GATTS_EVT_SC_CONFIRM:
        // Service Changed Confirmation.
        // No additional event structure applies.
        logger::instance().debug(
            "GATTS service change confirmation: c: 0x%04x",
            event_data.conn_handle);

        observer.service_change_confirmation(
            event_data.conn_handle);
        break;

    case BLE_GATTS_EVT_EXCHANGE_MTU_REQUEST:
        // Exchange MTU Request.
        // Reply with @ref sd_ble_gatts_exchange_mtu_reply.
        logger::instance().debug(
            "GATTS exchange mtu request: c: 0x%04x, client_rx_mtu: %u",
            event_data.conn_handle,
            event_data.params.exchange_mtu_request.client_rx_mtu);

        observer.exchange_mtu_request(
            event_data.conn_handle,
            event_data.params.exchange_mtu_request.client_rx_mtu);
        break;

    case BLE_GATTS_EVT_TIMEOUT:
        // Peer failed to respond to an ATT request in time.
        logger::instance().debug(
            "GATTS timeout: c: 0x%04x, source: %u",
            event_data.conn_handle,
            event_data.params.timeout.src);

        observer.timeout(
            event_data.conn_handle,
            event_data.params.timeout.src);
        break;

    case BLE_GATTS_EVT_HVN_TX_COMPLETE:
        // Handle Value Notification transmission complete.
        logger::instance().debug(
            "GATTS hvn tx completed: c: 0x%04x, n: %u",
            event_data.conn_handle,
            event_data.params.hvn_tx_complete.count);

        observer.handle_value_notifications_tx_completed(
            event_data.conn_handle,
            event_data.params.hvn_tx_complete.count);
        break;

    default:
        logger.warn("unhandled GATTS event: %u", event_type);
        break;
    }
}

/**
 * Reply to the peer's MTU exchange request. The reply must equal the MTU which
 * this device has requested as a client. If it has not requested one then use
 * the largest MTU that the stack supports.
 */
static void exchange_mtu_reply_default(ble::profile::connectable&  connectable,
                                       uint16_t                    connection_handle)
{
    ble::att::length_t const requested = connectable.gattc.operations
        ? connectable.gattc.operations->mtu_size_requested() : 0u;

    ble::att::length_t const server_rx_mtu = (requested != 0u)
        ? requested : connectable.stack.get_constraints().att_mtu_maximum_length;

    uint32_t const error_code =
        sd_ble_gatts_exchange_mtu_reply(connection_handle, server_rx_mtu);

    if (error_code != NRF_SUCCESS)
    {
        logger::instance().error(
            "sd_ble_gatts_exchange_mtu_reply(c: 0x%04x, mtu: %u) failed: %u",
            connection_handle, server_rx_mtu, error_code);
    }
}

void ble_gatts_event_default(ble::profile::connectable&     connectable,
                             enum BLE_GATTS_EVTS            event_type,
                             ble_gatts_evt_t const&         event_data)
{
    switch (event_type)
    {
    case BLE_GATTS_EVT_SYS_ATTR_MISSING:
        handle_system_attribute_missing(
            event_data.conn_handle,
            event_data.params.sys_attr_missing.hint);
        break;

    case BLE_GATTS_EVT_EXCHANGE_MTU_REQUEST:
        exchange_mtu_reply_default(connectable, event_data.conn_handle);
        break;

    case BLE_GATTS_EVT_RW_AUTHORIZE_REQUEST:
        // Only attributes added by a GATT server may require authorization.
        logger::instance().warn(
            "GATTS authorization request without a server: c: 0x%04x",
            event_data.conn_handle);
        authorization_deny(event_data.conn_handle,
                           event_data.params.authorize_request.type);
        break;

    default:
        // These do not require a reply.
        break;
    }
}

} // namespace nordic
