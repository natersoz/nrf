/**
 * @file ble/gap_scan_parameters.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Typically this header is included with ble/gap_scanning.h
 * It is separated out for readability.
 */

#pragma once

#include <cstdint>
#include <algorithm>

namespace ble
{
namespace gap
{

struct scan_parameters
{
public:
    /// The scan interval and window limits in 625 usec units: 2.5 msec to
    /// 40.96 sec. The window must not exceed the interval.
    /// @note The Bluetooth Core Specification limits legacy scanning to
    /// 0x4000 (10.24 sec); the Nordic softdevice accepts up to 0xFFFF.
    constexpr static const uint16_t interval_minimum = 0x0004u;
    constexpr static const uint16_t interval_maximum = 0xFFFFu;
    constexpr static const uint16_t window_minimum   = 0x0004u;

    /**
     * Convert from milliseconds to BLE scanning interval units of 0.625 msec.
     * The result is limited to [interval_minimum, interval_maximum].
     *
     * @param msec       A time interval expressed in milliseconds.
     * @return uint16_t  The number of 0.625 msec ticks used by the BLE
     *                   scanning interval tick count.
     */
    static constexpr uint16_t interval_msec(uint32_t msec);

    ~scan_parameters()                                  = default;

    scan_parameters(scan_parameters const&)             = default;
    scan_parameters(scan_parameters &&)                 = default;

    /// The members are const; assignment is not possible.
    scan_parameters& operator=(scan_parameters const&)  = delete;
    scan_parameters& operator=(scan_parameters&&)       = delete;

    /**
     * Default values for scan interval and window are fast scanning.
     * See BLUETOOTH SPECIFICATION Version 5.0 | Vol 3, Part C
     * Table A.1: Defined GAP timers (Sheet 5 of 6)
     *
     * T GAP: scan_fast_interval: 30-60 msec, scan_fast_window: 30 msec
     */
    scan_parameters(): interval(interval_msec(40)), window(interval_msec(30))
    {
    }

    /**
     * The interval is limited to [interval_minimum, interval_maximum] and the
     * window to [window_minimum, interval], so that the BLE stack accepts them.
     *
     * @param scan_interval The scan interval in 0.625 msec increments.
     * @param scan_window   The scan window   in 0.625 msec increments.
     */
    scan_parameters(uint16_t scan_interval, uint16_t scan_window):
        interval(std::clamp(scan_interval, interval_minimum, interval_maximum)),
        window(std::clamp(scan_window, window_minimum, interval))
    {
    }

    uint16_t const interval;    ///< 0.625 msec units
    uint16_t const window;      ///< 0.625 msec units
};

inline constexpr uint16_t scan_parameters::interval_msec(uint32_t msec)
{
    // Limit the milliseconds first, so that the conversion cannot overflow.
    constexpr uint32_t const msec_maximum = (interval_maximum * 625u) / 1000u;
    msec = std::min(msec, msec_maximum);

    uint32_t const ticks = (msec * 1000u) / 625u;
    return static_cast<uint16_t>(
        std::max(static_cast<uint32_t>(interval_minimum), ticks));
}

} // namespace gap
} // namespace ble
