/**
 * @file ble/nordic_ble_gap_scan_parameters.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/gap_scan_parameters.h"
#include <ble_gap.h>

namespace nordic
{

class ble_gap_scan_parameters: public ble_gap_scan_params_t
{
public:
    /// Timeout values are in 10 msec ticks.
    /// @note Timeouts are a Nordic invention, not BLE.
    constexpr static const uint16_t timeout_minimum   = BLE_GAP_SCAN_TIMEOUT_MIN;
    constexpr static const uint16_t timeout_unlimited = BLE_GAP_SCAN_TIMEOUT_UNLIMITED;

    ~ble_gap_scan_parameters()                                          = default;

    ble_gap_scan_parameters(ble_gap_scan_parameters const&)             = default;
    ble_gap_scan_parameters(ble_gap_scan_parameters &&)                 = default;
    ble_gap_scan_parameters& operator=(ble_gap_scan_parameters const&)  = default;
    ble_gap_scan_parameters& operator=(ble_gap_scan_parameters&&)       = default;

    /** Use the default values for ble::gap::scan_parameters (fast scanning). */
    ble_gap_scan_parameters() {
        ble::gap::scan_parameters const scan_params;
        this->init(scan_params);
    }

    /** User specified values: ble::gap::scan_parameters. */
    ble_gap_scan_parameters(ble::gap::scan_parameters const& scan_params) {
        this->init(scan_params);
    }

private:
    void init(ble::gap::scan_parameters const& scan_params);
};

} // namespace nordic

static_assert(ble::gap::scan_parameters::interval_minimum == BLE_GAP_SCAN_INTERVAL_MIN);
static_assert(ble::gap::scan_parameters::interval_maximum == BLE_GAP_SCAN_INTERVAL_MAX);
static_assert(ble::gap::scan_parameters::window_minimum   == BLE_GAP_SCAN_WINDOW_MIN);

