/**
 * @file ble/gap_connection_parameters.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Typically this header is included with ble/gap_types.h
 * It is separated out for readability.
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace ble
{
namespace gap
{

/// The connection interval range in 1.25 msec units: 7.5 msec to 4 sec.
inline constexpr uint16_t const connection_interval_minimum = 0x0006u;
inline constexpr uint16_t const connection_interval_maximum = 0x0C80u;

/// The supervision timeout range in 10 msec units: 100 msec to 32 sec.
inline constexpr uint16_t const supervision_timeout_minimum = 0x000Au;
inline constexpr uint16_t const supervision_timeout_maximum = 0x0C80u;

/**
 * Convert from milliseconds to BLE connection interval units of 1.25 msec,
 * rounding down, limited to
 * [connection_interval_minimum, connection_interval_maximum].
 *
 * @param interval_msec A time interval expressed in milliseconds.
 *
 * @return uint16_t The number of 1.25 msec ticks used by the BLE connection
 * interval tick count.
 */
inline constexpr uint16_t connection_interval_msec(uint32_t interval_msec)
{
    // Limit the milliseconds first, so that the conversion cannot overflow.
    constexpr uint32_t const msec_maximum = (connection_interval_maximum * 1250u) / 1000u;
    interval_msec = std::min(interval_msec, msec_maximum);

    uint32_t const ticks = (interval_msec * 1000u) / 1250u;
    return static_cast<uint16_t>(
        std::max(static_cast<uint32_t>(connection_interval_minimum), ticks));
}

/**
 * Convert from milliseconds to BLE supervision timeout units of 10 msec,
 * rounding down, limited to
 * [supervision_timeout_minimum, supervision_timeout_maximum].
 *
 * @param timeout_msec The supervision timeout expressed in milliseconds.
 *
 * @return uint16_t The number of 10 msec ticks used by the BLE
 * supervision timeout tick count.
 */
inline constexpr uint16_t supervision_timeout_msec(uint32_t timeout_msec)
{
    uint32_t const ticks = timeout_msec / 10u;
    return static_cast<uint16_t>(
        std::clamp(ticks,
                   static_cast<uint32_t>(supervision_timeout_minimum),
                   static_cast<uint32_t>(supervision_timeout_maximum)));
}

/**
 * @struct ble::gap::connection_parameters
 * @see Bluetooth Core Specification 5.0, Volume 3, Part C
 * 12.3 peripheral preferred connection parameters characteristic
 * Table 12.6: Format of the preferred connection parameters structured data
 *
 * This structure is the connection parameters of a connection or a request to
 * change them, and is the value of the Peripheral Preferred Connection
 * Parameters characteristic (ppcp) 0x2A04: 4 uint16_t, little endian, in the
 * order below.
 */
struct connection_parameters
{
    static constexpr uint16_t const unspecified_interval = 0xffffu;

    ~connection_parameters()                                        = default;

    connection_parameters(connection_parameters const&)             = default;
    connection_parameters(connection_parameters &&)                 = default;
    connection_parameters& operator=(connection_parameters const&)  = default;
    connection_parameters& operator=(connection_parameters&&)       = default;

    connection_parameters():
        interval_min(unspecified_interval),
        interval_max(unspecified_interval),
        slave_latency(0u),
        supervision_timeout(unspecified_interval)
    {
    }

    connection_parameters(uint16_t conn_interval_min,
                          uint16_t conn_interval_max,
                          uint16_t latency,
                          uint16_t conn_supervision_timeout):
        interval_min(conn_interval_min),
        interval_max(conn_interval_max),
        slave_latency(latency),
        supervision_timeout(conn_supervision_timeout)
    {
    }

    /** @{ Connection interval, minimum and maximum.
     * Units: 1.25 msec. Range: [0x0006:0x0C80]. 0xFFFF indicates unspecified.
     * Values outside the range (except 0xFFFF) are reserved for future use.
     */
    uint16_t interval_min;
    uint16_t interval_max;
    /** @} */

    /**
     * Core specification Volume 6, Part B, 4.5.1 Connection Events.
     * The number of connection events the peripheral is allowed to not respond
     * before timing out. Range: [0x0000:0x01F3],
     * Slave latency max =
     *      connection_supervision_timeout / (connection_interval * 2) - 1
     */
    uint16_t slave_latency;

    /**
     * Defines the connection supervisor timeout. Units: 10ms.
     * Range: 0xFFFF indicates no specific value requested.
     * Range: [0x000A:0x0C80]; 100 ms to 32 seconds.
     */
    uint16_t supervision_timeout;
};

// The PPCP value is this struct: 4 uint16_t in the order the specification
// requires.
static_assert(sizeof(connection_parameters) == sizeof(uint16_t) * 4u);
static_assert((offsetof(connection_parameters, interval_min)        == 0u) and
              (offsetof(connection_parameters, interval_max)        == 2u) and
              (offsetof(connection_parameters, slave_latency)       == 4u) and
              (offsetof(connection_parameters, supervision_timeout) == 6u),
              "The connection_parameters fields are in the specification order.");

} // namespace gap
} // namespace ble

