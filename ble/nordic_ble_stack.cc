/**
 * @file ble/nordic_ble_stack.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/nordic_ble_stack.h"
#include "ble/nordic_ble_stack_observer.h"
#include "ble/att.h"
#include "project_assert.h"
#include "std_error.h"
#include "nordic_error.h"
#include "logger.h"

#include <ble.h>
#include <nrf_sdh.h>
#include <nrf_sdm.h>
#include <nrf_mbr.h>
#include <ble_hci.h>

#include <cstdint>
#include <cstring>

/**
 * The NRF_ASSERT() handler of the Nordic SDK modules; for example the
 * Peer Manager, FDS and nrf_sdh. SoftDevice asserts are not reported here:
 * they go to app_error_fault_handler(), which nrf_sdh passes to
 * sd_softdevice_enable().
 *
 * @param line_num   Line number of the failing NRF_ASSERT call.
 * @param file_name  File name of the failing NRF_ASSERT call.
 */
void assert_nrf_callback(uint16_t line_num, const uint8_t *u_file_name)
{
    char const *file_name = reinterpret_cast<char const*>(u_file_name);
    assertion_failed(file_name, "nrf_sdk", line_num, "NRF_ASSERT");
}

/**
 * @details @see nrf5x_common.ld.
 * __data_start__ marks the beginning of the 'data' section within the linker
 * description file. The RAM region before the 'data' section is reserved for
 * use by the softdevice.
 *
 * @note If any other sections are placed in front of the __data_start__ marker
 * then the marker location needs to change as well.
 */
extern uint32_t __data_start__;

namespace nordic
{

uintptr_t const ble_stack::ram_base_address = reinterpret_cast<uintptr_t>(&__data_start__);

ble_stack::ble_stack(uint8_t conn_cfg_tag):
    ble::stack(),
    connection_configuration_tag(conn_cfg_tag)
{
}

/**
 * Initialize the SoftDevice and the BLE event interrupt.
 *
 * @note When debugging with remote gdb (the normal case), if the image is
 * updated via gdb 'load' and the gdb 'monitor reset' is not called,
 * this function will fail since the state of the BLE stack is still running.
 *
 * @todo nrf_sdh_enable_request() calls sd_softdevice_enable() with the
 * low frequency clock source #define NRF_SDH_CLOCK_LF_SRC in sdk_config.h;
 * NRF_CLOCK_LF_SRC_XTAL (1). These should be parameterized within this class.
 */
std::errc ble_stack::init(unsigned int peripheral_count,
                          unsigned int central_count)
{
    logger& logger = logger::instance();

    // The softdevice supports at most BLE_GAP_ROLE_COUNT_COMBINED_MAX links.
    // Tables indexed by connection handle are sized for it; e.g. in
    // nordic_ble_gattc_event_observable.cc and ble_conn_state.
    // Each count is checked first so that the sum cannot wrap.
    if ((peripheral_count > BLE_GAP_ROLE_COUNT_COMBINED_MAX) or
        (central_count    > BLE_GAP_ROLE_COUNT_COMBINED_MAX) or
        (peripheral_count + central_count > BLE_GAP_ROLE_COUNT_COMBINED_MAX))
    {
        logger.error("ble_stack::init(%u, %u): counts exceed %u",
                     peripheral_count, central_count,
                     BLE_GAP_ROLE_COUNT_COMBINED_MAX);
        return std::errc::invalid_argument;
    }

    // nrf_sdh_enable_request() notifies the softdevice request observers that
    // the softdevice is about to be enabled, then calls sd_softdevice_enable()
    // and enables the softdevice event interrupt.
    // If an observer is not ready then the enable is deferred: it returns
    // NRF_SUCCESS, the softdevice is not enabled, and the enable completes
    // when the observer calls nrf_sdh_request_continue(). The configuration
    // which follows requires the softdevice, so a deferred enable fails.
    uint32_t const error_code = nrf_sdh_enable_request();
    if (error_code != NRF_SUCCESS)
    {
        logger.error("nrf_sdh_enable_request() failed: 0x%04x '%s'",
                     error_code, nordic_error_string(error_code));
        ASSERT(0);
        return nordic_to_system_error(error_code);
    }

    if (not nrf_sdh_is_enabled())
    {
        logger.error("nrf_sdh_enable_request(): deferred by an observer");
        ASSERT(0);
        return std::errc::operation_in_progress;
    }

    // Set default settings. The user can override these by calling the same
    // functions with their application specific settings.
    // The Service Changed characteristic is included: a bonded client caches
    // the GATT table and rediscovers it only when it is indicated that the
    // table has changed; the Peer Manager sends the indication.
    // Note: the BLE MTU is set to maximum by default to accommodate client
    // requests that are in the valid range. Otherwise we cannot fill the request.
    std::errc error_link_count      = set_link_count(
        static_cast<uint8_t>(peripheral_count),
        static_cast<uint8_t>(central_count));
    std::errc error_custom_uuid     = set_gatt_custom_uuid_count(8u);
    std::errc error_table_size      = set_gatt_table_size(2048u);
    std::errc error_service_changed = set_service_changed_characteristic(true);
    std::errc error_mtu_max_size    = set_mtu_max_size(ble::att::mtu_length_maximum);

    if (is_failure(error_link_count))       { return error_link_count; }
    if (is_failure(error_custom_uuid))      { return error_custom_uuid; }
    if (is_failure(error_table_size))       { return error_table_size; }
    if (is_failure(error_service_changed))  { return error_service_changed; }
    if (is_failure(error_mtu_max_size))     { return error_mtu_max_size; }

    return errc_success;
}

ble::stack::version ble_stack::get_version() const
{
    // The version of the softdevice in flash, read from its info structure;
    // not the version of the headers this code was compiled with.
    // SD_VERSION_GET() is major * 1000000 + minor * 1000 + bugfix;
    // SD_ID_GET() is the variant, e.g. 132. Both are 0 if not present.
    uint32_t const sd_id      = SD_ID_GET(MBR_SIZE);
    uint32_t const sd_version_number = SD_VERSION_GET(MBR_SIZE);

    uint32_t sd_version = 0u;
    sd_version |= (sd_id & 0xFFu);
    sd_version <<= 8u;
    sd_version |= (sd_version_number / 1000000u) & 0xFFu;
    sd_version <<= 8u;
    sd_version |= (sd_version_number / 1000u % 1000u) & 0xFFu;
    sd_version <<= 8u;
    sd_version |= (sd_version_number % 1000u) & 0xFFu;

    ble_version_t nordic_version;
    uint32_t const error_code = sd_ble_version_get(&nordic_version);
    if (error_code != NRF_SUCCESS)
    {
        memset(&nordic_version, 0, sizeof(nordic_version));
    }

    version const version_info = {
        .link_layer_version = nordic_version.version_number,
        .company_id         = nordic_version.company_id,
        .vendor_specific    = {
            nordic_version.subversion_number,
            sd_version
        }
    };

    return version_info;
}

std::errc ble_stack::enable()
{
    uint32_t sd_base_address = ram_base_address;
    uint32_t error_code = sd_ble_enable(&sd_base_address);

    logger& logger = logger::instance();
    if (ram_base_address >= sd_base_address)
    {
        logger.info("RAM starts at 0x%08x, minimum required: 0x%08x, OK",
                    ram_base_address, sd_base_address);
    }
    else
    {
        logger.error("RAM starts at 0x%08x, minimum required: 0x%08x, FAIL",
                     ram_base_address, sd_base_address);
    }

    ASSERT(error_code == NRF_SUCCESS);
    if (error_code != NRF_SUCCESS)
    {
        return nordic_to_system_error(error_code);
    }

    nordic::ble_stack_observer_enable(true);
    return this->set_gatt_uuid_auto_add(true);
}

std::errc ble_stack::disable()
{
    // Disable by way of the softdevice handler, as init() enables it, so that
    // its observers are notified and the softdevice event interrupt is
    // disabled; calling sd_softdevice_disable() directly would leave the
    // handler believing that the softdevice is enabled.
    nordic::ble_stack_observer_enable(false);
    uint32_t const error_code = nrf_sdh_disable_request();
    if (error_code != NRF_SUCCESS)
    {
        logger::instance().error("nrf_sdh_disable_request() failed: 0x%04x '%s'",
                                 error_code, nordic_error_string(error_code));
        nordic::ble_stack_observer_enable(this->is_enabled());
    }
    return nordic_to_system_error(error_code);
}

bool ble_stack::is_enabled() const
{
    uint8_t is_enabled = 0u;
    sd_softdevice_is_enabled(&is_enabled);      // Always returns NRF_SUCCESS.
    return bool(is_enabled);
}

std::errc ble_stack::set_mtu_max_size(ble::att::length_t mtu_max_size)
{
    // The BLE event buffer is sized for mtu_length_maximum.
    if ((mtu_max_size < ble::att::mtu_length_minimum) or
        (mtu_max_size > ble::att::mtu_length_maximum))
    {
        logger::instance().error("set_mtu_max_size(%u): not in [%u, %u]",
                                 mtu_max_size,
                                 ble::att::mtu_length_minimum,
                                 ble::att::mtu_length_maximum);
        return std::errc::invalid_argument;
    }

    ble_cfg_t ble_cfg;
    memset(&ble_cfg, 0, sizeof(ble_cfg));

    ble_cfg.conn_cfg.conn_cfg_tag = this->connection_configuration_tag;
    ble_cfg.conn_cfg.params.gatt_conn_cfg.att_mtu = mtu_max_size;

    uint32_t const error_code = sd_ble_cfg_set(BLE_CONN_CFG_GATT,
                                               &ble_cfg,
                                               ram_base_address);
    if (error_code != NRF_SUCCESS)
    {
        logger::instance().error("set_mtu_max_size(%u): failed: 0x%04x '%s'",
                                 mtu_max_size,
                                 error_code, nordic_error_string(error_code));
    }
    else
    {
        this->constraints_.att_mtu_maximum_length = mtu_max_size;
    }

    return nordic_to_system_error(error_code);
}

std::errc ble_stack::set_link_count(uint8_t  peripheral_link_count,
                                    uint8_t  central_link_count,
                                    uint16_t event_length)
{
    logger& logger = logger::instance();

    ble_cfg_t ble_cfg;
    memset(&ble_cfg, 0, sizeof(ble_cfg));

    // Note: any of the configuration settings which are part of the
    // struct ble_conn_cfg_t member conn_cfg require the conn_cfg_tag.
    // For other settings, this tag must not be set.
    ble_cfg.conn_cfg.conn_cfg_tag = this->connection_configuration_tag;

    unsigned int const conn_count = peripheral_link_count + central_link_count;
    if (conn_count > BLE_GAP_ROLE_COUNT_COMBINED_MAX)
    {
        logger.error("set_link_count(%u, %u): count exceeds %u",
                     peripheral_link_count, central_link_count,
                     BLE_GAP_ROLE_COUNT_COMBINED_MAX);
        return std::errc::invalid_argument;
    }
    ble_cfg.conn_cfg.params.gap_conn_cfg.conn_count = static_cast<uint8_t>(conn_count);

    ble_cfg.conn_cfg.params.gap_conn_cfg.event_length = event_length;

    logger.debug("set_link_count(%u, %u), event_length: %u",
                 peripheral_link_count, central_link_count,
                 event_length);

    uint32_t const error_cfg_gap = sd_ble_cfg_set(BLE_CONN_CFG_GAP,
                                                  &ble_cfg,
                                                  ram_base_address);
    if (error_cfg_gap != NRF_SUCCESS)
    {
        logger.error("sd_ble_cfg_set(BLE_CONN_CFG_GAP), conn_count: %u, event_length: %u: failed: 0x%04x '%s'",
                     ble_cfg.conn_cfg.params.gap_conn_cfg.conn_count,
                     ble_cfg.conn_cfg.params.gap_conn_cfg.event_length,
                     error_cfg_gap, nordic_error_string(error_cfg_gap));
    }

    // Configure the connection roles.
    memset(&ble_cfg, 0, sizeof(ble_cfg));

    /// @todo For now if using a central, using only one SM for all centrals.
    uint8_t const central_sm_count = (central_link_count == 0u)
        ? 0u : BLE_GAP_ROLE_COUNT_CENTRAL_SEC_DEFAULT;

    // A peripheral advertises with one advertising set; a central-only
    // device does not advertise and reserves none.
    ble_cfg.gap_cfg.role_count_cfg.adv_set_count        = (peripheral_link_count == 0u)
        ? 0u : BLE_GAP_ADV_SET_COUNT_DEFAULT;
    ble_cfg.gap_cfg.role_count_cfg.periph_role_count    = peripheral_link_count;
    ble_cfg.gap_cfg.role_count_cfg.central_role_count   = central_link_count;
    ble_cfg.gap_cfg.role_count_cfg.central_sec_count    = central_sm_count;

    // The QoS channel survey measures the energy on the radio channels with
    // sd_ble_gap_qos_channel_survey_start(); it is not used.
    ble_cfg.gap_cfg.role_count_cfg.qos_channel_survey_role_available = false;

    uint32_t const error_cfg_role = sd_ble_cfg_set(BLE_GAP_CFG_ROLE_COUNT,
                                                   &ble_cfg,
                                                   ram_base_address);
    if (error_cfg_role != NRF_SUCCESS)
    {
        logger.error(
            "sd_ble_cfg_set(BLE_GAP_CFG_ROLE_COUNT): "
            "adv: %u, periph: %u, central: %u, sec: %u: failed: 0x%04x '%s'",
            ble_cfg.gap_cfg.role_count_cfg.adv_set_count,
            ble_cfg.gap_cfg.role_count_cfg.periph_role_count,
            ble_cfg.gap_cfg.role_count_cfg.central_role_count,
            ble_cfg.gap_cfg.role_count_cfg.central_sec_count,
            error_cfg_role, nordic_error_string(error_cfg_role));
    }

    uint32_t const error_code = (error_cfg_gap == NRF_SUCCESS) ? error_cfg_role
                                                               : error_cfg_gap;
    return nordic_to_system_error(error_code);
}

std::errc ble_stack::set_link_count(uint8_t peripheral_link_count,
                                    uint8_t central_link_count)
{
    return set_link_count(peripheral_link_count,
                          central_link_count,
                          BLE_GAP_EVENT_LENGTH_DEFAULT);
}

std::errc ble_stack::set_gatt_custom_uuid_count(uint8_t uuid_count)
{
    // Configure number of custom UUIDS.
    ble_cfg_t ble_cfg;
    memset(&ble_cfg, 0, sizeof(ble_cfg));

    ble_cfg.common_cfg.vs_uuid_cfg.vs_uuid_count = uuid_count;
    uint32_t const error_code = sd_ble_cfg_set(BLE_COMMON_CFG_VS_UUID,
                                               &ble_cfg,
                                               ram_base_address);
    if (error_code != NRF_SUCCESS)
    {
        logger::instance().error("set_gatt_custom_uuid_count(%u): failed: 0x%04x '%s'",
                                 uuid_count,
                                 error_code, nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

std::errc ble_stack::set_gatt_uuid_auto_add(bool auto_add)
{
    ble_opt_t ble_opt;
    memset(&ble_opt, 0, sizeof(ble_opt));

    ble_opt.gattc_opt.uuid_disc.auto_add_vs_enable = auto_add ? 1u : 0u;
    uint32_t const error_code = sd_ble_opt_set(BLE_GATTC_OPT_UUID_DISC,
                                               &ble_opt);
    if (error_code != NRF_SUCCESS)
    {
        logger::instance().error("set_gatt_uuid_auto_add(%u): failed: 0x%04x '%s'",
                                 auto_add,
                                 error_code, nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

std::errc ble_stack::set_gatt_table_size(size_t gatt_table_size)
{
    ble_cfg_t ble_cfg;
    memset(&ble_cfg, 0, sizeof(ble_cfg));

    ble_cfg.gatts_cfg.attr_tab_size.attr_tab_size = gatt_table_size;

    uint32_t const error_code = sd_ble_cfg_set(BLE_GATTS_CFG_ATTR_TAB_SIZE,
                                               &ble_cfg,
                                               ram_base_address);
    if (error_code != NRF_SUCCESS)
    {
        logger::instance().error("set_gatt_table_size(%u): failed: 0x%04x '%s'",
                                 gatt_table_size,
                                 error_code, nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

std::errc ble_stack::set_service_changed_characteristic(bool service_changed)
{
    ble_cfg_t ble_cfg;
    memset(&ble_cfg, 0x00, sizeof(ble_cfg));

    ble_cfg.gatts_cfg.service_changed.service_changed = service_changed;
    uint32_t const error_code = sd_ble_cfg_set(BLE_GATTS_CFG_SERVICE_CHANGED,
                                               &ble_cfg,
                                               ram_base_address);
    if (error_code != NRF_SUCCESS)
    {
        logger::instance().error("set_service_changed_characteristic(%u): failed: 0x%04x '%s'",
                                 service_changed,
                                 error_code, nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

} // namespace nordic
