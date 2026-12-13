/**
 * @file ble/gap_advertising.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * The interface for BLE advertising.
 */

#pragma once

#include "ble/gap_advertising_data.h"

#include <algorithm>
#include <cstdint>
#include <system_error>

namespace ble
{
namespace gap
{

/**
 * @interface advertising
 * A generic BLE advertising interface.
 *
 * Implement this interface:
 * + With vendor specific APIs and hardware
 * + To specify the profile suitable to the connection role:
 *   directed, undirected, scannable, connectable, etc.
 */
class advertising
{
public:
    /// Unspecified advertising interval; the implementation chooses one.
    static constexpr uint16_t const interval_unspecified = 0xFFFFu;

    /// The advertising interval range of legacy advertising in 0.625 msec
    /// units: 20 msec to 10.24 sec.
    static constexpr uint16_t const interval_minimum = 0x0020u;
    static constexpr uint16_t const interval_maximum = 0x4000u;

    /**
     * Convert from milliseconds to BLE advertising interval units of 0.625 msec,
     * rounding down, limited to [interval_minimum, interval_maximum].
     *
     * @param interval_msec A time interval expressed in milliseconds.
     * @return uint16_t     The number of 0.625 msec ticks used by the BLE
     *                      advertising interval tick count.
     */
    static constexpr uint16_t interval_msec(uint32_t interval_msec)
    {
        // Limit the milliseconds first, so that the conversion cannot overflow.
        constexpr uint32_t const msec_maximum = (interval_maximum * 625u) / 1000u;
        interval_msec = std::min(interval_msec, msec_maximum);

        uint32_t const ticks = (interval_msec * 1000u) / 625u;
        return static_cast<uint16_t>(
            std::max(static_cast<uint32_t>(interval_minimum), ticks));
    }

    virtual ~advertising()                      = default;

    advertising(advertising const&)             = delete;
    advertising(advertising &&)                 = delete;
    advertising& operator=(advertising const&)  = delete;
    advertising& operator=(advertising&&)       = delete;

    /**
     * Create the advertising class with a specific interval based on
     * 0.625 msec tick counts.
     *
     * @param advertising_interval The advertising interval in 0.625 msec ticks,
     *                             or interval_unspecified.
     */
    explicit advertising(uint16_t advertising_interval = interval_unspecified):
        data(),
        interval(advertising_interval)
    {
    }

    /**
     * Start advertising.
     * The advertising data contained in the public member data
     * will be used when advertising starts.
     *
     * @return std::errc The resulting error code; zero for success.
     */
    virtual std::errc start() = 0;

    /**
     * Stop advertising.
     *
     * @return std::errc The resulting error code; zero for success.
     */
    virtual std::errc stop() = 0;

    /**
     * Use the ltv_encode functions to set the advertising data into
     * this data struct.
     */
    advertising_data data;

    /// The advertising interval in 0.625 msec units.
    uint16_t interval;
};

} // namespace gap
} // namespace ble

