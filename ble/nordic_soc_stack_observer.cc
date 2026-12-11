/**
 * @file ble/nordic_soc_stack_observer.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 *
 * Receive the Nordic softdevice SoC events. This takes the place of the Nordic
 * SDK file nrf_sdh_soc.c.
 */

#include <nrf_error.h>
#include <nrf_sdh.h>
#include <nrf_sdh_soc.h>
#include <nrf_soc.h>

#include "ble/nordic_ble_event_strings.h"
#include "nordic_error.h"
#include "section_macros.h"
#include "logger.h"
#include "project_assert.h"

#include <cstdint>

// The linker defines the start of the section .sdh_soc_observers, and one past
// the last node in the section. The observer type is an unnamed struct and so
// cannot be used to declare them.
extern uint32_t const __start_sdh_soc_observers[];
extern uint32_t const __stop_sdh_soc_observers[];

/**
 * Retrieve all pending SoC events, such as flash operation completion, and
 * notify the observers registered in the linker section .sdh_soc_observers.
 */
static void nordic_soc_stack_event_handler(void* context)
{
    (void)context;

    auto const* const observers_begin =
        reinterpret_cast<nrf_sdh_soc_evt_observer_t*>(__start_sdh_soc_observers);
    auto const* const observers_end =
        reinterpret_cast<nrf_sdh_soc_evt_observer_t*>(__stop_sdh_soc_observers);

    uint32_t event_id = 0u;
    uint32_t event_result;

    while ((event_result = sd_evt_get(&event_id)) == NRF_SUCCESS)
    {
        logger::instance().debug("Nordic SoC event: 0x%02x %s", event_id,
                                 nordic::nrf_soc_event_string(
                                     static_cast<enum NRF_SOC_EVTS>(event_id)));

        for (auto const* observer = observers_begin;
             observer < observers_end; ++observer)
        {
            if (observer->handler)
            {
                observer->handler(event_id, observer->p_context);
            }
        }
    }

    if (event_result != NRF_ERROR_NOT_FOUND)
    {
        // The only other documented result is NRF_ERROR_INVALID_ADDR,
        // a programming error; so this asserts.
        logger::instance().error("sd_evt_get() failed: 0x%04x '%s'",
                                 event_result, nordic_error_string(event_result));
        ASSERT(0);
    }
}

// clang-tidy requires the check name without a parenthesised reason.
// NOLINTNEXTLINE clang-diagnostic-unused-const-variable
static nrf_sdh_stack_observer_t const sdh_soc_stack_event_observer
    IN_SECTION(".sdh_stack_observers") =
{
    .handler    = nordic_soc_stack_event_handler,
    .p_context  = nullptr
};
