/**
 * @file ppi.cc Nordic's Programmable Peripheral Interface
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ppi.h"
#include "nrf_cmsis.h"
#include "nordic_critical_section.h"
#include "project_assert.h"

#include <iterator>
#include <type_traits>

/// The channels given out by ppi_channel_allocate(): [0:16].
/// The S132 SoftDevice reserves channels [17:19] while it is enabled; see
/// NRF_SOC_SD_PPI_CHANNELS_SD_ENABLED_MSK in nrf_soc.h.
static ppi_channel_t const ppi_channel_count_app = 17u;

ppi_channel_t ppi_channel_allocate(uint32_t volatile *task_register_pointer,
                                   uint32_t volatile *event_register_pointer,
                                   uint32_t volatile *fork_register_pointer)
{
    // task_register_pointer or event_register_pointer must be non-null.
    // Otherwise the channel is not reserved and may be given to the next
    // caller.
    ASSERT((task_register_pointer != nullptr) or (event_register_pointer != nullptr));
    NRF_PPI_Type* const ppi_registers = reinterpret_cast<NRF_PPI_Type *>(NRF_PPI_BASE);
    static_assert(ppi_channel_count_app <= std::extent_v<decltype(NRF_PPI_Type::CH)>);

    // Find and claim the channel atomically: another context could otherwise
    // find the same channel free before it is claimed here.
    nordic::auto_critical_section critical_section;

    for (ppi_channel_t ppi_channel = 0u; ppi_channel < ppi_channel_count_app; ++ppi_channel)
    {
        PPI_CH_Type const volatile& ppi_ch = ppi_registers->CH[ppi_channel];
        if ((ppi_ch.EEP == 0u) and (ppi_ch.TEP == 0u))
        {
            ppi_channel_bind_task( ppi_channel, task_register_pointer);
            ppi_channel_bind_event(ppi_channel, event_register_pointer);
            ppi_channel_bind_fork( ppi_channel, fork_register_pointer);

            return ppi_channel;
        }
    }

    // None are available. This is not expected to happen.
    ASSERT(0);
    return ppi_channel_invalid;
}

void ppi_channel_release(ppi_channel_t ppi_channel)
{
    // Allow the release function to be called for non-allocated PPI channels.
    // Silently ignore it.
    if (ppi_channel != ppi_channel_invalid)
    {
        ppi_channel_disable(ppi_channel);

        ppi_channel_bind_task( ppi_channel, nullptr);
        ppi_channel_bind_event(ppi_channel, nullptr);
        ppi_channel_bind_fork( ppi_channel, nullptr);
    }
}

void ppi_channel_bind_task(ppi_channel_t ppi_channel, uint32_t volatile *task_register_pointer)
{
    NRF_PPI_Type* const ppi_registers = reinterpret_cast<NRF_PPI_Type *>(NRF_PPI_BASE);
    ASSERT(ppi_channel < std::size(ppi_registers->CH));

    ppi_registers->CH[ppi_channel].TEP = reinterpret_cast<uintptr_t>(task_register_pointer);
}

void ppi_channel_bind_event(ppi_channel_t ppi_channel, uint32_t volatile *event_register_pointer)
{
    NRF_PPI_Type* const ppi_registers = reinterpret_cast<NRF_PPI_Type *>(NRF_PPI_BASE);
    ASSERT(ppi_channel < std::size(ppi_registers->CH));

    ppi_registers->CH[ppi_channel].EEP = reinterpret_cast<uintptr_t>(event_register_pointer);
}

void ppi_channel_bind_fork(ppi_channel_t ppi_channel, uint32_t volatile *event_register_pointer)
{
    NRF_PPI_Type* const ppi_registers = reinterpret_cast<NRF_PPI_Type *>(NRF_PPI_BASE);

    // Note: even though FORK[] is allocated larger than CH[],
    // use size of CH[] as the ASSERT check.
    // The upper 12 channels are Nordic reserved.
    ASSERT(ppi_channel < std::size(ppi_registers->CH));

    ppi_registers->FORK[ppi_channel].TEP = reinterpret_cast<uintptr_t>(event_register_pointer);
}

void ppi_channel_enable(ppi_channel_t ppi_channel)
{
    NRF_PPI_Type* const ppi_registers = reinterpret_cast<NRF_PPI_Type *>(NRF_PPI_BASE);
    ASSERT(ppi_channel < std::size(ppi_registers->CH));

    ppi_registers->CHENSET = (1u << ppi_channel);
}

void ppi_channel_disable(ppi_channel_t ppi_channel)
{
    NRF_PPI_Type* const ppi_registers = reinterpret_cast<NRF_PPI_Type *>(NRF_PPI_BASE);
    ASSERT(ppi_channel < std::size(ppi_registers->CH));

    ppi_registers->CHENCLR = (1u << ppi_channel);
}
