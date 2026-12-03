/**
 * @file ble/nordic_ble_gap_advertising.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Base implementation for Nordic softdevice based advertising.
 */

#pragma once

#include "ble/gap_advertising.h"

namespace nordic
{

/**
 * @class nordic::ble_gap_advertising
 * Base implementation for Nordic softdevice based advertising.
 */
class ble_gap_advertising: public ble::gap::advertising
{
public:

    virtual ~ble_gap_advertising()                              = default;
    ble_gap_advertising()                                       = delete;

    ble_gap_advertising(ble_gap_advertising const&)             = delete;
    ble_gap_advertising(ble_gap_advertising &&)                 = delete;
    ble_gap_advertising& operator=(ble_gap_advertising const&)  = delete;
    ble_gap_advertising& operator=(ble_gap_advertising&&)       = delete;

    /**
     * Create the advertising class with a specific interval based on
     * 0.625 msec tick counts.
     *
     * @param advertising_interval The advertising interval in 0.625 msec ticks.
     *                             When unspecified, interval_default is used.
     */
    ble_gap_advertising(uint16_t advertising_interval = advertising::interval_unspecified);

    /// The interval used when the interval is unspecified: 100 msec.
    static constexpr uint16_t const interval_default =
        advertising::interval_msec(100u);

    /**
     * Start advertising.
     * The advertising data contained in the public member advertising_data
     * will be used when advertising starts.
     *
     * @return std::errc The resulting error code; zero for success.
     *                   Starting while advertising is an error.
     */
    virtual std::errc start() override;

    /**
     * Stop advertising.
     *
     * @return std::errc The resulting error code; zero for success.
     *                   Stopping when not advertising is an error.
     */
    virtual std::errc stop() override;

private:
    /// Assigned by the softdevice when the advertising set is first configured.
    uint8_t advertising_handle_;
};

} // namespace nordic
