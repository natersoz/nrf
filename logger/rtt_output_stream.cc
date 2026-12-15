/**
 * @file rtt_output_stream.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "rtt_output_stream.h"
#include "segger_rtt.h"

#include <cstdint>

// This stream always writes to the RTT "Terminal" output.
static constexpr rtt_channel_t const rtt_channel = 0u;

rtt_output_stream::~rtt_output_stream()
{
}

rtt_output_stream::rtt_output_stream(void* buffer, size_t buffer_size)
{
    rtt_channel_alloc const rtt_chn = {
        .direction   = rtt_channel_alloc::up,
        .channel     = 0u,
        .buffer      = buffer,
        .buffer_size = buffer_size
    };

    segger_rtt_channel_allocate(&rtt_chn);
}

size_t rtt_output_stream::write(void const *buffer, size_t length)
{
    return SEGGER_RTT_Write(rtt_channel, buffer, length);
}

size_t rtt_output_stream::write_pending() const
{
    return SEGGER_RTT_WritePending(rtt_channel);
}

size_t rtt_output_stream::write_avail() const
{
    return SEGGER_RTT_WriteAvailable(rtt_channel);
}

/**
 * Wait for the RTT host to read the pending output. Return when the output
 * has been read, or when the host has stopped reading: when no host is
 * attached the output would never be read.
 */
void rtt_output_stream::flush()
{
    // The number of polls without the host reading before giving up;
    // several milliseconds at 64 MHz. J-Link polls RTT every few milliseconds.
    constexpr uint32_t const stall_poll_limit = 20'000u;

    size_t   pending    = this->write_pending();
    uint32_t stall_poll = 0u;
    while ((pending > 0u) and (stall_poll < stall_poll_limit))
    {
        size_t const pending_now = this->write_pending();
        stall_poll = (pending_now < pending) ? 0u : (stall_poll + 1u);
        pending    = pending_now;
    }
}

