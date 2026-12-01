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
#include "ble/profile_connectable.h"
#include "ble/gattc_event_observer.h"
#include "ble/gattc_operations.h"
#include "logger.h"

#include <ble_gatt.h>
#include <cmsis_gcc.h>

namespace nordic
{

void ble_gattc_event_notify(ble::gattc::event_observer&     observer,
                            enum BLE_GATTC_EVTS             event_type,
                            ble_gattc_evt_t const&          event_data)
{
    logger &logger = logger::instance();

    switch (event_type)
    {
    case BLE_GATTC_EVT_CHAR_VAL_BY_UUID_READ_RSP:
        // Read By UUID Response event.
        // See ble_gattc_evt_char_val_by_uuid_read_rsp_t.
        {
            ble_gattc_evt_char_val_by_uuid_read_rsp_t const &read_rsp =
                event_data.params.char_val_by_uuid_read_rsp;

            // Data is held in (handle, value) pairs. The length in bytes
            // of the value is value_length.
            uint32_t const  value_length = read_rsp.value_len;
            uint8_t  const* hv_pair_ptr  = read_rsp.handle_value;

            for (uint16_t iter = 0u;
                 iter < event_data.params.char_val_by_uuid_read_rsp.count; ++iter)
            {
                uint16_t handle = *hv_pair_ptr++;
                handle <<= 8u;
                handle |= *hv_pair_ptr++;
                handle = __REV16(handle);   // 16-bit endian swap.

                observer.read_characteristic_by_uuid_response(
                    event_data.conn_handle,
                    nordic::to_att_error_code(event_data.gatt_status),
                    event_data.error_handle,
                    handle,
                    &hv_pair_ptr,
                    value_length);

                hv_pair_ptr += value_length;
            }
        }
        break;

    case BLE_GATTC_EVT_READ_RSP:
        // Read Response event.
        // See ble_gattc_evt_read_rsp_t.
        observer.read_response(
            event_data.conn_handle,
            nordic::to_att_error_code(event_data.gatt_status),
            event_data.error_handle,
            event_data.params.read_rsp.handle,
            event_data.params.read_rsp.data,
            event_data.params.read_rsp.offset,
            event_data.params.read_rsp.len);
        break;

    case BLE_GATTC_EVT_CHAR_VALS_READ_RSP:
        // Read multiple Response event.
        // See ble_gattc_evt_char_vals_read_rsp_t.
        observer.read_multi_response(
            event_data.conn_handle,
            nordic::to_att_error_code(event_data.gatt_status),
            event_data.error_handle,
            event_data.params.char_vals_read_rsp.values,
            event_data.params.char_vals_read_rsp.len);
        break;

    case BLE_GATTC_EVT_WRITE_RSP:
        // Write Response event.
        // See ble_gattc_evt_write_rsp_t.
        observer.write_response(
            event_data.conn_handle,
            nordic::to_att_error_code(event_data.gatt_status),
            event_data.error_handle,
            nordic::to_att_write_op_code(event_data.params.write_rsp.write_op),
            event_data.params.write_rsp.handle,
            event_data.params.write_rsp.data,
            event_data.params.write_rsp.offset,
            event_data.params.write_rsp.len);
        break;

    case BLE_GATTC_EVT_HVX:
        // Handle Value Notification or Indication event.
        // Confirm indication with sd_ble_gattc_hv_confirm.
        // See ble_gattc_evt_hvx_t.
        switch (event_data.params.hvx.type)
        {
        case BLE_GATT_HVX_NOTIFICATION:
            observer.handle_notification(
                event_data.conn_handle,
                nordic::to_att_error_code(event_data.gatt_status),
                event_data.error_handle,
                event_data.params.hvx.handle,
                event_data.params.hvx.data,
                event_data.params.hvx.len);
            break;

        case BLE_GATT_HVX_INDICATION:
            observer.handle_indication(
                event_data.conn_handle,
                nordic::to_att_error_code(event_data.gatt_status),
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
        observer.exchange_mtu_response(
            event_data.conn_handle,
            nordic::to_att_error_code(event_data.gatt_status),
            event_data.error_handle,
            event_data.params.exchange_mtu_rsp.server_rx_mtu);
        break;

    case BLE_GATTC_EVT_TIMEOUT:
        // Timeout event.
        // See ble_gattc_evt_timeout_t.
        observer.timeout(
            event_data.conn_handle,
            nordic::to_att_error_code(event_data.gatt_status),
            event_data.error_handle);
        break;

    case BLE_GATTC_EVT_WRITE_CMD_TX_COMPLETE:
        // Write without Response transmission complete.
        // See ble_gattc_evt_write_cmd_tx_complete_t.
        observer.write_command_tx_completed(
            event_data.conn_handle,
            nordic::to_att_error_code(event_data.gatt_status),
            event_data.error_handle,
            event_data.params.write_cmd_tx_complete.count);
        break;

    default:
        break;
    }
}

} // namespace nordic
