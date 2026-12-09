/**
 * @file ble/nordic_ble_stack_observer.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include <ble.h>
#include <nrf_sdh.h>
#include <nrf_sdh_ble.h>

#include "ble/att.h"
#include "ble/nordic_ble_event_strings.h"
#include "ble/nordic_ble_stack_observer.h"
#include "section_macros.h"
#include "logger.h"
#include "project_assert.h"

#include <cstddef>
#include <cstdint>

/// The largest MTU that nordic::ble_stack::set_mtu_max_size() allows.
constexpr size_t const gatt_mtu_size_max = ble::att::mtu_length_maximum;

// Use an native type as a backing store for the event type.
// This will guarantee portable proper alignment.
using event_buffer_type_t = uint32_t;

constexpr size_t const event_buffer_byte_size =
    BLE_EVT_LEN_MAX(gatt_mtu_size_max);

constexpr size_t const event_buffer_size =
    (event_buffer_byte_size / sizeof(event_buffer_type_t)) + 1u;

/// BLE events may only be retrieved while the softdevice has BLE enabled.
static bool volatile is_ble_enabled = false;

void nordic::ble_stack_observer_enable(bool enable)
{
    is_ble_enabled = enable;
}

/**
 * Notify BLE observers registered in linker section .sdh_ble_observers
 * of the BLE events received from the Nordic softdevice.
 *
 * @param ble_event_ptr A pointer to the BLE event.
 */
static void event_notify(ble_evt_t const* ble_event_ptr)
{
    /// Locate the start and stop of the linker section .sdh_ble_observers.
    /// The observers registered in this section are notified of BLE events.
    /// @note __stop_sdh_ble_observers is one past the last node in the section.
    /// It is the address of whatever follows; it must not be dereferenced.
    extern uint32_t __start_sdh_ble_observers;
    extern uint32_t __stop_sdh_ble_observers;

    nrf_sdh_ble_evt_observer_t *observers_begin =
        reinterpret_cast<nrf_sdh_ble_evt_observer_t *>(&__start_sdh_ble_observers);
    nrf_sdh_ble_evt_observer_t *observers_end =
        reinterpret_cast<nrf_sdh_ble_evt_observer_t *>(&__stop_sdh_ble_observers);

    for (nrf_sdh_ble_evt_observer_t *observer = observers_begin;
         observer < observers_end; ++observer)
    {
        // No need to check for all-FF's as uninitialized FLASH.
        // The section is only as long as the number of nodes placed in it.
        if (observer->handler)
        {
            observer->handler(ble_event_ptr, observer->p_context);
        }
    }
}

/**
 * Receive all Nordic softdevice BLE stack events and dispatch these same
 * events to the linker section .sdh_ble_observers for these observers to
 * receive them.
 *
 * @note While this is an extra layer of processing (we could call
 * nordic_ble_event_handler() directly with this data) encapsulating this
 * stack event in one place makes sense.
 */
static void nordic_stack_event_handler(void* context)
{
    (void) context;

    if (not is_ble_enabled)
    {
        // The softdevice event interrupt is enabled prior to BLE and is shared
        // with SoC events.
        return;
    }

    logger& logger = logger::instance();

    /// @todo Consider making this static, global to this module.
    event_buffer_type_t ble_event_buffer[event_buffer_size];

    ble_evt_t const* ble_event_ptr = reinterpret_cast<ble_evt_t const*>(ble_event_buffer);

    // Any error ends the loop. Repeating the call would produce the same error.
    for (;;)
    {
        // sd_ble_evt_get() replaces the buffer length with the event length,
        // so it must be set for each event.
        uint16_t ble_event_len = static_cast<uint16_t>(sizeof(ble_event_buffer));

        uint32_t const event_result = sd_ble_evt_get(
            reinterpret_cast<uint8_t *>(ble_event_buffer), &ble_event_len);

        switch (event_result)
        {
        case NRF_SUCCESS:
            // The event was received from the Nordic BLE stack. Process it.
            // This is the one place that logs every BLE event, by id and
            // name, before the observers in ".sdh_ble_observers" receive it.
            // The observers may log the event details.
            // Advertising reports are not logged: a scanning central receives
            // many of them; the central logs each device once.
            if (ble_event_ptr->header.evt_id != BLE_GAP_EVT_ADV_REPORT)
            {
                logger.debug("Nordic BLE event: 0x%02x %s",
                             ble_event_ptr->header.evt_id,
                             nordic::event_string(ble_event_ptr->header.evt_id));
            }
            event_notify(ble_event_ptr);
            break;

        case NRF_ERROR_NOT_FOUND:
            // The BLE event queue is empty. Done processing events for now.
            return;

        case NRF_ERROR_DATA_SIZE:
            logger.error(
                "nordic_stack_event_handler(): buffer too small: 0x%p, %u / %u",
                ble_event_buffer, sizeof(ble_event_buffer), ble_event_len);
            ASSERT(0);
            return;

        case NRF_ERROR_INVALID_ADDR:
            logger.error(
                "nordic_stack_event_handler(): alignment error: 0x%p, %u",
                ble_event_buffer, sizeof(ble_event_buffer));
            ASSERT(0);
            return;

        default:
            // Unknown event_result code.
            logger.error(
                "nordic_stack_event_handler(): event result code: %u 0x%x",
                event_result, event_result);
            ASSERT(0);
            return;
        }
    }
}

// For whatever reason clang-tidy is not accepting the reason in parens.
// NOLINTNEXTLINE clang-diagnostic-unused-const-variable
static nrf_sdh_stack_observer_t const sdh_stack_event_observer
    IN_SECTION(".sdh_stack_observers") =
{
    .handler    = nordic_stack_event_handler,
    .p_context  = nullptr
};
