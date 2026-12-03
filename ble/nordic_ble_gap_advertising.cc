/**
 * @file ble/nordic_ble_gap_advertising.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/gap_types.h"
#include "ble/nordic_ble_gap_advertising.h"
#include "ble/nordic_ble_gap_advertising_params.h"

#include "logger.h"
#include "nordic_error.h"

#include <ble.h>
#include <ble_gap.h>
#include <nrf_error.h>

static_assert(
    ble::gap::advertising_data::max_length == BLE_GAP_ADV_SET_DATA_SIZE_MAX);

namespace nordic
{

ble_gap_advertising::ble_gap_advertising(uint16_t advertising_interval):
    ble::gap::advertising(advertising_interval),
    advertising_handle_(BLE_GAP_ADV_SET_HANDLE_NOT_SET)
{
}

std::errc ble_gap_advertising::start()
{
    logger &logger = logger::instance();

    logger.debug("adv_data: %p, %u", this->data.data(), this->data.size());

    logger.write_data(logger::level::debug,
                      this->data.data(), this->data.size(), true);

    ble_gap_adv_data_t const nordic_advertising_data = {
        // Advertising data:
        .adv_data = {
            .p_data = this->data.data(),
            .len    = static_cast<uint16_t>(this->data.size())
        },
        // Scan/Response data:
        .scan_rsp_data = {
            .p_data = nullptr,
            .len    = 0u
        }
    };

    uint16_t const advertising_interval =
        (this->interval == interval_unspecified) ? interval_default
                                                 : this->interval;

    nordic::gap_advertising_params_t advertising_params(advertising_interval);

    // The first call creates the advertising set and assigns the handle;
    // later calls reconfigure it.
    uint32_t error_code = sd_ble_gap_adv_set_configure(
        &this->advertising_handle_,
        &nordic_advertising_data,
        &advertising_params);

    if (error_code != NRF_SUCCESS)
    {
        logger.error("sd_ble_gap_adv_set_configure(h: 0x%02x) failed: "
                     "0x%04x '%s'", this->advertising_handle_,
                     error_code, nordic_error_string(error_code));
        return nordic_to_system_error(error_code);
    }

    /// @todo config_tag should be obtained from nordic::ble_stack.
    /// @note This must not be BLE_CONN_CFG_TAG_DEFAULT.
    /// @see  typedef struct ble_conn_cfg_t::conn_cfg_tag comments in
    ///       Nordic softdevice header ble.h.
    constexpr uint8_t const nordic_config_tag = 1u;
    error_code = sd_ble_gap_adv_start(this->advertising_handle_, nordic_config_tag);
    if (error_code != NRF_SUCCESS)
    {
        logger.error("sd_ble_gap_adv_start(h: 0x%02x) failed: 0x%04x '%s'",
                     this->advertising_handle_,
                     error_code, nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

std::errc ble_gap_advertising::stop()
{
    uint32_t const error_code = sd_ble_gap_adv_stop(this->advertising_handle_);
    if (error_code != NRF_SUCCESS)
    {
        // Not advertising: never started, or stopped by a connection.
        logger::instance().debug(
            "sd_ble_gap_adv_stop(h: 0x%02x) failed: 0x%04x '%s'",
            this->advertising_handle_,
            error_code, nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

} // namespace nordic
