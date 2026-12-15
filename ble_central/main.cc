/**
 * @file ble_central/main.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "clocks.h"
#include "leds.h"
#include "buttons.h"
#include "logger.h"
#include "segger_rtt.h"
#include "rtt_output_stream.h"
#include "rtc_observer.h"
#include "timer_observer.h"
#include "stack_usage.h"
#include "version_info.h"
#include "project_assert.h"

#include "ble/att.h"
#include "ble/gap_connection.h"
#include "ble/gap_event_logger.h"
#include "ble/gap_types.h"
#include "ble/gatt_enum_types.h"
#include "ble/gattc_service_builder.h"
#include "ble/gatt_service.h"
#include "ble/gatt_characteristic.h"
#include "ble/gatt_descriptors.h"
#include "ble/nordic_ble_event_observer.h"
#include "ble/profile_central.h"

#include "ble/nordic_ble_gap_operations.h"
#include "ble/nordic_ble_gap_scanning.h"
#include "ble/nordic_ble_gattc_operations.h"
#include "ble/nordic_ble_peer.h"
#include "ble/nordic_ble_stack.h"

#include "ble_gap_connection.h"
#include "ble_gattc_observer.h"

#include <cmsis_gcc.h>
#include "nrf_cmsis.h"

// The RTT output buffer holds the log until the RTT host reads it.
// Scanning logs many advertising reports from startup; size the buffer to
// hold several seconds of them so that none are lost before the host
// attaches after a reset.
static char rtt_os_buffer[16384u];

static std::array<ble::gatt::service,         16u>  services_list;
static std::array<ble::gatt::characteristic,  32u>  characteristics_list;
static std::array<ble::gatt::descriptor_base, 32u>  descriptors_list;

static void free_lists_alloc(ble::gattc::service_builder &service_builder)
{
    for (auto& node : services_list)
    {
        service_builder.free_list.services.push_back(node);
    }

    for (auto& node : characteristics_list)
    {
        service_builder.free_list.characteristics.push_back(node);
    }

    for (auto& node : descriptors_list)
    {
        service_builder.free_list.descriptors.push_back(node);
    }
}

int main(void)
{
    stack_fill(0xACCE55ED);
    lfclk_enable(LFCLK_SOURCE_XO);

    rtc_observable<> rtc_1(1u, 32u);
    rtc_1.start();

    rtt_output_stream rtt_os(rtt_os_buffer, sizeof(rtt_os_buffer));
    logger& logger = logger::instance();
    logger.set_rtc(rtc_1);
    logger.set_level(logger::level::debug);
    logger.set_output_stream(rtt_os);

    segger_rtt_enable();

    leds_board_init();
    buttons_board_init();

    logger.info("--- BLE central ---");

    logger.write_data(logger::level::debug,
                      NRF_FICR->DEVICEADDR,
                      8u, false, io::data_prefix::address);

    constexpr uint8_t const             nordic_config_tag = 1u;
    nordic::ble_stack                   ble_stack(nordic_config_tag);

    // The connection parameters requested when connecting: interval 100 to
    // 200 msec, no peripheral latency and a 4 second supervision timeout.
    ble::gap::connection_parameters const connection_parameters(
        ble::gap::connection_interval_msec(100),
        ble::gap::connection_interval_msec(200),
        0u,
        ble::gap::supervision_timeout_msec(4000u));

    // The ATT MTU requested of the peripheral, which accepts it. An
    // application would size it for the values it reads and is notified of.
    ble::att::length_t const mtu_size = 240u;

    nordic::ble_gap_scanning                gap_scanning(nordic_config_tag);
    nordic::ble_gap_operations              gap_operations;
    ble_gap_connection                      gap_connection(gap_operations,
                                                           gap_scanning,
                                                           connection_parameters,
                                                           mtu_size,
                                                           rtc_1);

    ble_gattc_observer                      gattc_observer;
    nordic::ble_gattc_operations            gattc_operations;
    nordic::ble_gattc_discovery_operations  gattc_service_discovery;
    ble::gattc::service_builder             gattc_service_builder(gattc_service_discovery);
    free_lists_alloc(gattc_service_builder);

    ble::profile::central                   ble_central(ble_stack,
                                                        gap_connection,
                                                        gattc_observer,
                                                        gattc_operations,
                                                        gattc_service_builder);

    // Register our ble::profile::central object to receive BLE notifications
    // from the Nordic BLE stack. The GAP event logger is notified first.
    ble::gap::event_logger gap_event_logger(logger::level::info);
    nordic::register_gap_event_observer(gap_event_logger);
    nordic::register_ble_connectable(ble_central);

    unsigned int const peripheral_count = 0u;
    unsigned int const central_count    = 1u;
    [[maybe_unused]] std::errc const stack_init_error =
        ble_central.stack.init(peripheral_count, central_count);
    ASSERT(stack_init_error == std::errc{});

    [[maybe_unused]] std::errc const stack_enable_error = ble_central.stack.enable();
    ASSERT(stack_enable_error == std::errc{});

    ble::stack::version const version = ble_central.stack.get_version();

    logger::instance().info("version: %s, git hash: %02x%02x%02x%02x",
                            version_info.version,
                            version_info.git_hash[0u],
                            version_info.git_hash[1u],
                            version_info.git_hash[2u],
                            version_info.git_hash[3u]);

    logger::instance().info(
        "BLE stack version: link layer: %u, company id: 0x%04x, vendor: 0x%x",
        version.link_layer_version,
        version.company_id,
        version.vendor_specific[0u]);

    logger::instance().info(
        "BLE softdevice %u, version: %u.%u.%u",
        static_cast<uint8_t>(version.vendor_specific[1] >> 24u),
        static_cast<uint8_t>(version.vendor_specific[1] >> 16u),
        static_cast<uint8_t>(version.vendor_specific[1] >>  8u),
        static_cast<uint8_t>(version.vendor_specific[1] >>  0u));

    ble_peer_init();
    if (not ble_peer_is_initialized())
    {
        logger.error("peer manager init failed: no bonding");
        ASSERT(0);
    }

    // Hold button 1 during reset to delete the stored bonds.
    if (button_state_get(0u))
    {
        logger.info("Button 1 held: deleting bonds");
        ble_peer_delete_all();
    }

    logger.info("stack: free: %5u 0x%04x, size: %5u 0x%04x",
                stack_free(), stack_free(), stack_size(), stack_size());

    logger.info("alloc: services: %u 0x%04x, characteristics: %u 0x%04x, descriptors: %u 0x%04x",
                std::size(services_list),        sizeof(services_list),
                std::size(characteristics_list), sizeof(characteristics_list),
                std::size(descriptors_list),     sizeof(descriptors_list));

    if (ble_central.scanning().start() != std::errc{})
    {
        logger.error("scanning start failed");
    }

    for (;;)
    {
        // flush() returns once the RTT host has read the log output, or has
        // stopped reading it. The host reads RTT memory while the CPU sleeps.
        logger.flush();
        __WFE();
    }
}
