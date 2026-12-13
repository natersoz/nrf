/**
 * @file ble/nordic_ble_gap_scanning.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * The Nordic SoftDevice implementation of ble::gap::scanning.
 */

#pragma once

#include "ble/gap_scanning.h"
#include "ble/nordic_ble_gap_scan_parameters.h"

#include <ble_gap.h>

namespace nordic
{

/**
 * @class nordic::ble_gap_scanning
 * Implement ble::gap::scanning for the Nordic softdevice using the simplest
 * options:
 *  + No extended scan capabilities enabled,
 *  + Passive scanning: no scan requests are sent, so scan response data is
 *    not received.
 */
class ble_gap_scanning: public ble::gap::scanning
{
public:
    virtual ~ble_gap_scanning() override                    = default;

    ble_gap_scanning(ble_gap_scanning const&)               = delete;
    ble_gap_scanning(ble_gap_scanning &&)                   = delete;
    ble_gap_scanning& operator=(ble_gap_scanning const&)    = delete;
    ble_gap_scanning& operator=(ble_gap_scanning&&)         = delete;

    /// How long a connect attempt waits for the peer to advertise,
    /// in 10 msec units: 5 seconds.
    static constexpr uint16_t const connect_timeout = 500u;

    /**
     * Scan with the default interval and window: fast scanning.
     *
     * @param nordic_config_tag The SoftDevice connection configuration tag
     *                          used to connect: the one given to the
     *                          nordic::ble_stack.
     */
    explicit ble_gap_scanning(uint8_t nordic_config_tag);

    /**
     * Scan with the interval and window specified, in 0.625 msec units.
     * The window is limited to the interval; @see ble::gap::scan_parameters.
     *
     * @param nordic_config_tag The SoftDevice connection configuration tag.
     */
    ble_gap_scanning(uint8_t  nordic_config_tag,
                     uint16_t scanning_interval,
                     uint16_t scanning_window);

    /**
     * Start scanning. Each advertising report is delivered as a
     * gap::event_observer::advertising_report(); scanning then pauses
     * until resume() is called.
     */
    virtual std::errc start() override;

    /**
     * Resume scanning after a BLE_GAP_EVT_ADV_REPORT; the SoftDevice pauses
     * scanning when it delivers a report.
     */
    virtual std::errc resume() override;

    /** Stop scanning. */
    virtual std::errc stop() override;

    /**
     * Connect to a peripheral from a central. Scanning stops. If the peer
     * does not advertise within connect_timeout, the attempt ends with a
     * gap::event_observer::timeout_expiration(), reason connection.
     *
     * @param peer_address          The address of the peripheral.
     * @param connection_parameters The connection parameters requested.
     *
     * @return std::errc The resulting error code; zero for success.
     */
    virtual std::errc connect(
        ble::gap::address               const&  peer_address,
        ble::gap::connection_parameters const&  connection_parameters) override;

private:
    uint8_t const                   nordic_config_tag_;

    /// The Nordic form of the immutable base class scan_parameters.
    nordic::ble_gap_scan_parameters const scan_parameters_;
    uint8_t                         response_data_[response_max_length];
    ble_data_t                      nordic_response_data_;

    void init_response_data();
};

} // namespace nordic

