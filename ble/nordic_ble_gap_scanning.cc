/**
 * @file ble/nordic_ble_gap_scanning.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * The Nordic SoftDevice implementation of ble::gap::scanning.
 */

#include "ble/nordic_ble_gap_scanning.h"
#include "ble/nordic_ble_gap_address.h"
#include "nordic_error.h"
#include "logger.h"
#include <cstring>

static_assert(nordic::ble_gap_scanning::response_max_length ==
              BLE_GAP_SCAN_BUFFER_MIN);

namespace nordic
{

void ble_gap_scanning::init_response_data()
{
    memset(this->response_data_, 0, sizeof(this->response_data_));
    this->nordic_response_data_.p_data = this->response_data_;
    this->nordic_response_data_.len    = sizeof(this->response_data_);
}

ble_gap_scanning::ble_gap_scanning(uint8_t nordic_config_tag):
    ble::gap::scanning(),
    nordic_config_tag_(nordic_config_tag),
    scan_parameters_(this->scan_parameters)
{
    ble_gap_scanning::init_response_data();
}

ble_gap_scanning::ble_gap_scanning(uint8_t  nordic_config_tag,
                                   uint16_t scanning_interval,
                                   uint16_t scanning_window):
    ble::gap::scanning(ble::gap::scan_parameters(scanning_interval,
                                                 scanning_window)),
    nordic_config_tag_(nordic_config_tag),
    scan_parameters_(this->scan_parameters)
{
    ble_gap_scanning::init_response_data();
}

std::errc ble_gap_scanning::start()
{
    uint32_t const error_code =
        sd_ble_gap_scan_start(&this->scan_parameters_,
                              &this->nordic_response_data_);

    if (error_code != NRF_SUCCESS)
    {
        logger::instance().error("sd_ble_gap_scan_start() failed: 0x%04x '%s'",
                                 error_code, nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

std::errc ble_gap_scanning::resume()
{
    // With no scan parameters the SoftDevice resumes the paused scan,
    // writing the next report into the buffer given.
    uint32_t const error_code =
        sd_ble_gap_scan_start(nullptr, &this->nordic_response_data_);

    if (error_code != NRF_SUCCESS)
    {
        logger::instance().error("sd_ble_gap_scan_start(resume) failed: 0x%04x '%s'",
                                 error_code, nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

std::errc ble_gap_scanning::stop()
{
    uint32_t const error_code = sd_ble_gap_scan_stop();
    if (error_code != NRF_SUCCESS)
    {
        logger::instance().error("sd_ble_gap_scan_stop() failed: 0x%04x '%s'",
                                 error_code, nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

std::errc ble_gap_scanning::connect(
    ble::gap::address               const&  peer_address,
    ble::gap::connection_parameters const&  connection_parameters)
{
    nordic::ble_gap_address gap_addr(peer_address);

    ble_gap_conn_params_t const gap_conn_params = {
        .min_conn_interval  = connection_parameters.interval_min,
        .max_conn_interval  = connection_parameters.interval_max,
        .slave_latency      = connection_parameters.slave_latency,
        .conn_sup_timeout   = connection_parameters.supervision_timeout
    };

    // Scan for the peer with the same interval and window, but give up if
    // the peer stops advertising: the softdevice then reports a
    // BLE_GAP_EVT_TIMEOUT with source BLE_GAP_TIMEOUT_SRC_CONN.
    nordic::ble_gap_scan_parameters connect_scan_parameters = this->scan_parameters_;
    connect_scan_parameters.timeout = connect_timeout;

    logger::instance().debug("ble_gap_scanning::connect: timeout: %u msec",
                             connect_scan_parameters.timeout * 10u);

    uint32_t const error_code = sd_ble_gap_connect(&gap_addr,
                                                   &connect_scan_parameters,
                                                   &gap_conn_params,
                                                   this->nordic_config_tag_);
    if (error_code != NRF_SUCCESS)
    {
        logger::instance().error("sd_ble_gap_connect() failed: 0x%04x '%s'",
                                 error_code, nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

} // namespace nordic
