/**
 * @file nordic_ble_gap_logger.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * GAP address logging for the Nordic softdevice types.
 */

#pragma once

#include <ble_gap.h>
#include "logger.h"

namespace nordic
{

/// @return char const* The name of a Nordic BLE_GAP_ADDR_TYPES value.
char const* ble_gap_addr_type_string(uint8_t addr_type);

/**
 * Log a Nordic GAP address on one line, most significant octet first.
 *
 * @param log_level The level to log at.
 * @param prefix    Text written before the address; e.g. "GAP connect: ".
 * @param addr      The address to log.
 */
void log_address(logger::level          log_level,
                 char const*            prefix,
                 ble_gap_addr_t const&  addr);

} // namespace nordic
