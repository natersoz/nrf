/**
 * @file ble/nordic_ble_common_event_observer.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * The default ble::common::event_observer implementation; it replies to the
 * Nordic softdevice, hence the file name.
 */

#include "ble/common_event_observer.h"
#include "logger.h"
#include "nordic_error.h"

#include <nrf_error.h>
#include <ble.h>

namespace ble
{
namespace common
{

void event_observer::memory_request(uint16_t            connection_handle,
                                    memory_type         memory_type,
                                    std::size_t         memory_length,
                                    uint16_t            memory_alignment)
{
    (void)memory_length;
    (void)memory_alignment;

    logger &logger = logger::instance();
    logger.debug("memory_request(0x%04x, %u)", connection_handle,
                 static_cast<unsigned int>(memory_type));

    // No memory is supplied: queued writes are handled by the application.
    uint32_t const error_code = sd_ble_user_mem_reply(connection_handle, nullptr);
    if (error_code != NRF_SUCCESS)
    {
        // The peer may have disconnected before the reply.
        logger.error("sd_ble_user_mem_reply(0x%04x) failed: 0x%04x '%s'",
                     connection_handle, error_code,
                     nordic_error_string(error_code));
    }
}

void event_observer::memory_release(uint16_t            connection_handle,
                                    memory_type         memory_type,
                                    void*               memory_address,
                                    std::size_t         memory_length)
{
    (void)connection_handle;
    (void)memory_type;
    (void)memory_address;
    (void)memory_length;

    logger::instance().error("memory_release(): unexpected call");
}

} // namespace common
} // namespace ble
