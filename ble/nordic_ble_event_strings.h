/**
 * @file ble/nordic_ble_event_strings.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include <ble.h>
#include <ble_gap.h>
#include <ble_gatts.h>
#include <ble_gattc.h>
#include <ble_l2cap.h>
#include <nrf_soc.h>

#include <cstdint>

namespace nordic
{

// Each function returns the name of a softdevice event for logging,
// or "<GROUP>_UNKNOWN" for a value the softdevice headers do not define.

/// @return The name of a BLE common event; e.g. "BLE_EVT_USER_MEM_REQUEST".
char const* ble_event_string(enum BLE_COMMON_EVTS ble_event);

/// @return The name of a BLE GAP event; e.g. "BLE_GAP_EVT_CONNECTED".
char const* ble_gap_event_string(enum BLE_GAP_EVTS ble_gap_event);

/// @return The name of a BLE GATT server event; e.g. "BLE_GATTS_EVT_WRITE".
char const* ble_gatts_event_string(enum BLE_GATTS_EVTS ble_gatts_event);

/// @return The name of a BLE GATT client event; e.g. "BLE_GATTC_EVT_HVX".
char const* ble_gattc_event_string(enum BLE_GATTC_EVTS ble_gattc_event);

/// @return The name of a BLE L2CAP event; e.g. "BLE_L2CAP_EVT_CH_RX".
char const* ble_l2cap_event_string(enum BLE_L2CAP_EVTS ble_l2cap_event);

/// @return The name of a SoC event, from sd_evt_get();
///         e.g. "NRF_EVT_FLASH_OPERATION_SUCCESS".
char const* nrf_soc_event_string(enum NRF_SOC_EVTS nrf_soc_event);

/**
 * @return The name of any BLE event, from sd_ble_evt_get(), found by the
 *         range of the event id. SoC events use separate ids;
 *         @see nrf_soc_event_string().
 */
char const* event_string(uint16_t nordic_event);

} // namespace nordic
