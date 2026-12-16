/**
 * @file nordic_ble_gattc_event_observable.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Provide attachment and notifications for the ble::gattc::event_observer class
 * into the Nordic BLE observables.
 */

#include "ble/att.h"
#include "ble/nordic_ble_att.h"
#include "ble/nordic_ble_event_observer.h"
#include "ble/nordic_ble_gattc_operations.h"
#include "ble/gattc_event_observer.h"
#include "logger.h"

#include <ble_gap.h>
#include <ble_gatt.h>

#include <array>

namespace nordic
{

/// For each connection handle, whether the last Execute Write Request sent
/// cancelled the prepared writes. Connection handles are assigned by the
/// softdevice from 0 up to the number of links configured, which
/// ble_stack::init() limits to BLE_GAP_ROLE_COUNT_COMBINED_MAX.
static std::array<bool volatile, BLE_GAP_ROLE_COUNT_COMBINED_MAX>
    execute_write_cancelled{};

void gattc_execute_write_sent(uint16_t connection_handle, bool cancelled)
{
    if (connection_handle < execute_write_cancelled.size())
    {
        execute_write_cancelled[connection_handle] = cancelled;
    }
}

bool gattc_execute_write_cancelled(uint16_t connection_handle)
{
    return (connection_handle < execute_write_cancelled.size())
        ? execute_write_cancelled[connection_handle] : false;
}

void ble_gattc_event_notify(ble::gattc::event_observer&     observer,
                            enum BLE_GATTC_EVTS             event_type,
                            ble_gattc_evt_t const&          event_data)
{
    logger &logger = logger::instance();

    // The event parameters are valid only upon success.
    ble::att::error_code const error_code =
        nordic::to_att_error_code(event_data.gatt_status);
    bool const is_success = (error_code == ble::att::error_code::success);

    switch (event_type)
    {
    case BLE_GATTC_EVT_CHAR_VAL_BY_UUID_READ_RSP:
        // Read By UUID Response event.
        // See ble_gattc_evt_char_val_by_uuid_read_rsp_t.
        {
            ble_gattc_evt_char_val_by_uuid_read_rsp_t const &read_rsp =
                event_data.params.char_val_by_uuid_read_rsp;

            uint16_t const count = is_success ? read_rsp.count : 0u;
            if (count == 0u)
            {
                // The observer must be told that the read has completed.
                observer.read_characteristic_by_uuid_response(
                    event_data.conn_handle,
                    is_success ? ble::att::error_code::attribute_not_found
                               : error_code,
                    event_data.error_handle,
                    ble::att::handle_invalid,
                    nullptr,
                    0u);
            }

            // Data is held in (handle, value) pairs. The length in bytes
            // of the value is value_len. The handle is little endian.
            uint8_t const* hv_pair_ptr = read_rsp.handle_value;

            for (uint16_t iter = 0u; iter < count; ++iter)
            {
                uint16_t const handle = static_cast<uint16_t>(
                    hv_pair_ptr[0] | (hv_pair_ptr[1] << 8u));
                hv_pair_ptr += sizeof(handle);

                observer.read_characteristic_by_uuid_response(
                    event_data.conn_handle,
                    error_code,
                    event_data.error_handle,
                    handle,
                    hv_pair_ptr,
                    read_rsp.value_len);

                hv_pair_ptr += read_rsp.value_len;
            }
        }
        break;

    case BLE_GATTC_EVT_READ_RSP:
        // Read Response event.
        // See ble_gattc_evt_read_rsp_t.
        {
            ble_gattc_evt_read_rsp_t const& read_rsp = event_data.params.read_rsp;

            observer.read_response(
                event_data.conn_handle,
                error_code,
                event_data.error_handle,
                is_success ? read_rsp.handle : ble::att::handle_invalid,
                is_success ? read_rsp.data   : nullptr,
                is_success ? read_rsp.offset : 0u,
                is_success ? read_rsp.len    : 0u);
        }
        break;

    case BLE_GATTC_EVT_CHAR_VALS_READ_RSP:
        // Read multiple Response event.
        // See ble_gattc_evt_char_vals_read_rsp_t.
        {
            ble_gattc_evt_char_vals_read_rsp_t const& read_rsp =
                event_data.params.char_vals_read_rsp;

            observer.read_multi_response(
                event_data.conn_handle,
                error_code,
                event_data.error_handle,
                is_success ? read_rsp.values : nullptr,
                is_success ? read_rsp.len    : 0u);
        }
        break;

    case BLE_GATTC_EVT_WRITE_RSP:
        // Write Response event.
        // See ble_gattc_evt_write_rsp_t.
        {
            ble_gattc_evt_write_rsp_t const& write_rsp = event_data.params.write_rsp;

            // The softdevice reports a cancel as an execute.
            ble::att::op_code write_op_code = nordic::to_att_write_op_code(write_rsp.write_op);
            if ((write_op_code == ble::att::op_code::write_execute_request) and
                nordic::gattc_execute_write_cancelled(event_data.conn_handle))
            {
                write_op_code = ble::att::op_code::write_execute_cancel;
            }

            observer.write_response(
                event_data.conn_handle,
                error_code,
                event_data.error_handle,
                is_success ? write_op_code : ble::att::op_code::invalid,
                is_success ? write_rsp.handle : ble::att::handle_invalid,
                is_success ? write_rsp.data   : nullptr,
                is_success ? write_rsp.offset : 0u,
                is_success ? write_rsp.len    : 0u);
        }
        break;

    case BLE_GATTC_EVT_HVX:
        // Handle Value Notification or Indication event.
        // See ble_gattc_evt_hvx_t.
        if (not is_success)
        {
            logger.error("BLE_GATTC_EVT_HVX: status: 0x%04x",
                         event_data.gatt_status);
            break;
        }

        switch (event_data.params.hvx.type)
        {
        case BLE_GATT_HVX_NOTIFICATION:
            observer.handle_notification(
                event_data.conn_handle,
                error_code,
                event_data.error_handle,
                event_data.params.hvx.handle,
                event_data.params.hvx.data,
                event_data.params.hvx.len);
            break;

        case BLE_GATT_HVX_INDICATION:
            // The observer confirms; sd_ble_gattc_hv_confirm().
            observer.handle_indication(
                event_data.conn_handle,
                error_code,
                event_data.error_handle,
                event_data.params.hvx.handle,
                event_data.params.hvx.data,
                event_data.params.hvx.len);
            break;

        default:
            logger.error("BLE_GATTC_EVT_HVX: unknown type: %u",
                         event_data.params.hvx.type);
            break;
        }
        break;

    case BLE_GATTC_EVT_EXCHANGE_MTU_RSP:
        // Exchange MTU Response event.
        // See ble_gattc_evt_exchange_mtu_rsp_t.
        // Upon failure the MTU remains the minimum.
        observer.exchange_mtu_response(
            event_data.conn_handle,
            error_code,
            event_data.error_handle,
            is_success ? event_data.params.exchange_mtu_rsp.server_rx_mtu
                       : ble::att::mtu_length_minimum);
        break;

    case BLE_GATTC_EVT_TIMEOUT:
        // Timeout event.
        // See ble_gattc_evt_timeout_t. The status is not that of a response.
        observer.timeout(
            event_data.conn_handle,
            ble::att::error_code::unknown,
            event_data.error_handle);
        break;

    case BLE_GATTC_EVT_WRITE_CMD_TX_COMPLETE:
        // Write without Response transmission complete.
        // See ble_gattc_evt_write_cmd_tx_complete_t.
        observer.write_command_tx_completed(
            event_data.conn_handle,
            error_code,
            event_data.error_handle,
            is_success ? event_data.params.write_cmd_tx_complete.count : 0u);
        break;

    default:
        break;
    }
}

} // namespace nordic
