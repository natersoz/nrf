/**
 * @file ble/nordic_ble_stack_observer.h
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

namespace nordic
{

/**
 * Enable or disable the retrieval of BLE events from the softdevice.
 * Enable once sd_ble_enable() succeeds. Disable before the softdevice is
 * disabled.
 */
void ble_stack_observer_enable(bool enable);

} // namespace nordic
