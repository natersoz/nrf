/**
 * @file saadc.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "saadc.h"
#include "ppi.h"
#include "logger.h"
#include "nrf_cmsis.h"
#include "arm_utilities.h"
#include "project_assert.h"

#include <iterator>

/// The number of SAADC analog input conversion channels.
static saadc_input_channel_t const SAADC_INPUT_COUNT = 8u;

/// The SAADC time of conversion in microseconds.
static uint32_t const t_acq_conv = 2u;

/// Interrupt registers are 32-bits wide.
/// Use this value to clear all interrupts.
static uint32_t const interrupts_clear_all = UINT32_MAX;

/**
 * @struct saadc_control_block_t
 * There is one SAADC on an nrf5x SoC. True for both nrf52832 and nrf52840.
 * SAADC_IRQn is the interrupt line.
 */
struct saadc_control_block_t
{
    /// Pointer to the SAADC peripheral instance registers.
    NRF_SAADC_Type * const saadc_registers;

    /**
     * SAADC peripheral instance IRQ number.
     * Since there is only one SAADC per SoC, this is set to SAADC_IRQn.
     */
    IRQn_Type const irq_type;

    int16_t* sample_data_pointer;

    ppi_channel_t ppi_trigger;
    ppi_channel_t ppi_sample;

    /// The user supplied callback function, called with the SAADC events.
    saadc_event_handler_t handler;

    /// The user supplied context.
    /// This is carried by the SAADC interface but never modified by the driver.
    void *context;
};

static void irq_handler_saadc(struct saadc_control_block_t* saadc_control);

static struct saadc_control_block_t saadc_instance_0 =
{
    .saadc_registers     = reinterpret_cast<NRF_SAADC_Type *>(NRF_SAADC_BASE),
    .irq_type            = SAADC_IRQn,
    .sample_data_pointer = nullptr,
    .ppi_trigger         = ppi_channel_invalid,
    .ppi_sample          = ppi_channel_invalid,
    .handler             = nullptr,
    .context             = nullptr
};

extern "C" void SAADC_IRQHandler(void)
{
    irq_handler_saadc(&saadc_instance_0);
}

/**
 * @return bool true if the SAADC.ENABLE register is set to enable.
 *              false if the SAADC.ENABLE register is cleared; not enabled.
 */
static bool saadc_is_enabled(struct saadc_control_block_t const *saadc_control)
{
    return bool(saadc_control->saadc_registers->ENABLE & SAADC_ENABLE_ENABLE_Enabled);
}

/**
 * See nRF52 Section 15.8.1 Peripheral Interface, Interrupt clearing
 * Clearing an interrupt may take 4 cycles. Read the register to insure the
 * interrupt is cleared before exiting the ISR.
 */
static void saadc_clear_event_register(uint32_t volatile* saadc_register)
{
    *saadc_register = 0u;
    volatile uint32_t dummy = *saadc_register;
    (void) dummy;
}

static uint32_t t_acq_usec(enum saadc_tacq_t t_acq)
{
    switch (t_acq)
    {
    case saadc_tacq__3_usec: return  3u;
    case saadc_tacq__5_usec: return  5u;
    case saadc_tacq_10_usec: return 10u;
    case saadc_tacq_15_usec: return 15u;
    case saadc_tacq_20_usec: return 20u;
    case saadc_tacq_40_usec: return 40u;
    default:
        ASSERT(0);
        return 0u;
    }
}

void saadc_input_configure(
    saadc_input_channel_t           input_channel,
    enum saadc_input_drive_t        drive,
    enum saadc_input_select_t       analog_in_positive,
    enum saadc_input_termination_t  termination_positive,
    enum saadc_input_select_t       analog_in_negative,
    enum saadc_input_termination_t  termination_negative,
    enum saadc_gain_t               gain,
    enum saadc_reference_select_t   reference_select,
    enum saadc_tacq_t               t_acq)
{
    ASSERT(input_channel < SAADC_INPUT_COUNT);
    ASSERT(not saadc_conversion_in_progress());

    ASSERT(static_cast<uint8_t>(analog_in_positive)    <= saadc_input_select_VDD);
    ASSERT(static_cast<uint8_t>(analog_in_negative)    <= saadc_input_select_VDD);
    ASSERT(static_cast<uint8_t>(termination_positive)  <= saadc_input_termination_pull_middle);
    ASSERT(static_cast<uint8_t>(termination_negative)  <= saadc_input_termination_pull_middle);
    ASSERT(static_cast<uint8_t>(gain)                  <= saadc_gain_mul_4);
    ASSERT(static_cast<uint8_t>(reference_select)      <= saadc_reference_VDD_div_4);
    ASSERT(static_cast<uint8_t>(t_acq)                 <= saadc_tacq_40_usec);
    ASSERT(static_cast<uint8_t>(drive)                 <= saadc_input_differential);

    NRF_SAADC_Type *saadc_registers = saadc_instance_0.saadc_registers;

    saadc_registers->CH[input_channel].PSELP = analog_in_positive;
    saadc_registers->CH[input_channel].PSELN = analog_in_negative;

    // Note: Burst mode is disabled and oversampling not used.
    uint32_t const channel_config =
        (termination_positive   << SAADC_CH_CONFIG_RESP_Pos)   |
        (termination_negative   << SAADC_CH_CONFIG_RESN_Pos)   |
        (gain                   << SAADC_CH_CONFIG_GAIN_Pos)   |
        (reference_select       << SAADC_CH_CONFIG_REFSEL_Pos) |
        (t_acq                  << SAADC_CH_CONFIG_TACQ_Pos)   |
        (drive                  << SAADC_CH_CONFIG_MODE_Pos)   |
        0;

    saadc_registers->CH[input_channel].CONFIG = channel_config;
    saadc_disable_limit_event(input_channel);
}

void saadc_input_configure_single_ended(
    saadc_input_channel_t           input_channel,
    enum saadc_input_select_t       analog_in_positive,
    enum saadc_input_termination_t  termination_positive,
    enum saadc_gain_t               gain,
    enum saadc_reference_select_t   reference_select,
    enum saadc_tacq_t               t_acq)
{
    saadc_input_configure(
        input_channel,
        saadc_input_single_ended,
        analog_in_positive,
        termination_positive,
        saadc_input_select_NC,
        saadc_input_termination_pull_down,
        gain,
        reference_select,
        t_acq
    );
}

void saadc_input_disable(saadc_input_channel_t input_channel)
{
    // Set registers CH[].PSELP, CH[].PSELN, CH[].CONFIG to defaults
    saadc_input_configure(
        input_channel,
        saadc_input_single_ended,
        saadc_input_select_NC,
        saadc_input_termination_none,
        saadc_input_select_NC,
        saadc_input_termination_none,
        saadc_gain_div_6,
        saadc_reference_600mV,
        saadc_tacq_10_usec
    );
}

bool saadc_input_is_enabled(saadc_input_channel_t input_channel)
{
    ASSERT(input_channel < SAADC_INPUT_COUNT);
    NRF_SAADC_Type *saadc_registers = saadc_instance_0.saadc_registers;
    return (saadc_registers->CH[input_channel].PSELP != saadc_input_select_NC);
}

void saadc_init(enum saadc_conversion_resolution_t  resolution,
                saadc_event_handler_t               saadc_handler,
                void*                               context,
                uint8_t                             irq_priority)
{
    ASSERT(not saadc_is_enabled(&saadc_instance_0));
    ASSERT(static_cast<uint8_t>(resolution) <= saadc_conversion_resolution_14_bit);
    ASSERT(interrupt_priority_is_valid(irq_priority));

    // Short hand for readability.
    NRF_SAADC_Type* const saadc_registers = saadc_instance_0.saadc_registers;

    saadc_instance_0.sample_data_pointer = nullptr;
    saadc_instance_0.handler = saadc_handler;
    saadc_instance_0.context = context;

    ASSERT(SAADC_INPUT_COUNT == std::size(saadc_registers->CH));

    // During the life time of this driver - until deinit() is called -
    // the SAADC EVENTS_STARTED event will trigger the SAADC TASKS_SAMPLE
    // task to start taking samples using PPI. Otherwise this would have to be
    // done in the ISR and introduce software latency as sample jitter.
    saadc_instance_0.ppi_sample = ppi_channel_allocate(
        &saadc_registers->TASKS_SAMPLE,
        &saadc_registers->EVENTS_STARTED,
        nullptr);

    ppi_channel_enable(saadc_instance_0.ppi_sample);
    logger::instance().debug("ppi sample channel: %u", saadc_instance_0.ppi_sample);

    // Defer allocation of the saadc_instance_0.ppi_trigger until a client
    // requests it via the call to saadc_conversion_start_on_trigger().

    saadc_registers->INTEN          = 0u;
    saadc_registers->ENABLE         = 0u;

    saadc_registers->INTENCLR       = interrupts_clear_all;
    saadc_registers->RESOLUTION     = resolution;
    saadc_registers->OVERSAMPLE     = 0u;   // disable oversampling.
    saadc_registers->SAMPLERATE     = 0u;   // A task triggers conversions.

    saadc_registers->RESULT.PTR     = 0u;   // Init conversion results:
    saadc_registers->RESULT.MAXCNT  = 0u;   // nullptr, zero length.

    for (saadc_input_channel_t input_channel = 0u;
         input_channel < SAADC_INPUT_COUNT; ++input_channel)
    {
        saadc_input_disable(input_channel);
    }

    NVIC_SetPriority(saadc_instance_0.irq_type, irq_priority);
    NVIC_ClearPendingIRQ(saadc_instance_0.irq_type);
}

void saadc_deinit(void)
{
    if (not saadc_is_enabled(&saadc_instance_0))
    {
        logger::instance().warn("saadc_deinit(): SAADC not enabled");
    }

    NRF_SAADC_Type *saadc_registers = saadc_instance_0.saadc_registers;

    NVIC_DisableIRQ(saadc_instance_0.irq_type);
    NVIC_ClearPendingIRQ(saadc_instance_0.irq_type);

    /// Release our PPI channels.
    ppi_channel_release(saadc_instance_0.ppi_trigger);
    ppi_channel_release(saadc_instance_0.ppi_sample);

    saadc_instance_0.sample_data_pointer = nullptr;
    saadc_instance_0.ppi_trigger = ppi_channel_invalid;
    saadc_instance_0.ppi_sample  = ppi_channel_invalid;

    saadc_registers->INTEN  = 0u;   // Disable all interrupts
    saadc_registers->ENABLE = 0u;   // Disable SAADC operation

    // Clear all SAADC events.
    saadc_clear_event_register(&saadc_registers->EVENTS_STARTED);
    saadc_clear_event_register(&saadc_registers->EVENTS_END);
    saadc_clear_event_register(&saadc_registers->EVENTS_DONE);
    saadc_clear_event_register(&saadc_registers->EVENTS_RESULTDONE);
    saadc_clear_event_register(&saadc_registers->EVENTS_CALIBRATEDONE);
    saadc_clear_event_register(&saadc_registers->EVENTS_STOPPED);

    for (saadc_input_channel_t input_channel = 0u;
         input_channel < SAADC_INPUT_COUNT; ++input_channel)
    {
        saadc_clear_event_register(&saadc_registers->EVENTS_CH[input_channel].LIMITH);
        saadc_clear_event_register(&saadc_registers->EVENTS_CH[input_channel].LIMITL);
    }
}

/**
 * Wait for an SAADC event, then clear it.
 * @return bool true if the event occurred; false if the wait timed out.
 */
static bool saadc_event_wait(uint32_t volatile* saadc_event_register)
{
    // At 64 MHz this is a few milliseconds, well beyond the calibration time.
    uint32_t const spin_limit = 100000u;
    for (uint32_t spin = 0u; spin < spin_limit; ++spin)
    {
        if (*saadc_event_register)
        {
            saadc_clear_event_register(saadc_event_register);
            return true;
        }
    }
    return false;
}

bool saadc_calibrate(void)
{
    ASSERT(not saadc_conversion_in_progress());

    NRF_SAADC_Type* const saadc_registers = saadc_instance_0.saadc_registers;

    // Mask the SAADC interrupts so that the CALIBRATEDONE and STOPPED events
    // are handled here and not passed to the client handler.
    uint32_t const interrupts_enabled = saadc_registers->INTENSET;
    saadc_registers->INTENCLR = interrupts_clear_all;

    saadc_registers->ENABLE = 1u;

    saadc_clear_event_register(&saadc_registers->EVENTS_CALIBRATEDONE);
    saadc_clear_event_register(&saadc_registers->EVENTS_STOPPED);

    saadc_registers->TASKS_CALIBRATEOFFSET = 1u;
    bool const calibrated = saadc_event_wait(&saadc_registers->EVENTS_CALIBRATEDONE);

    saadc_registers->TASKS_STOP = 1u;
    bool const stopped = saadc_event_wait(&saadc_registers->EVENTS_STOPPED);

    NVIC_ClearPendingIRQ(saadc_instance_0.irq_type);
    saadc_registers->INTENSET = interrupts_enabled;

    if (not (calibrated and stopped))
    {
        logger::instance().warn("saadc_calibrate(): timed out: calibrated: %u, stopped: %u",
                                calibrated, stopped);
    }

    return calibrated;
}

void saadc_conversion_start(int16_t*              destination_pointer,
                            uint16_t              destination_length,
                            uint32_t volatile*    event_register)
{
    (void)destination_length;
    ASSERT(not saadc_conversion_in_progress());
    ASSERT(destination_pointer);

    NRF_SAADC_Type *saadc_registers = saadc_instance_0.saadc_registers;

    struct saadc_conversion_info_t const channel_conversion = saadc_conversion_info();
    ASSERT(channel_conversion.channel_count <= destination_length);

    saadc_registers->ENABLE = 1u;

    // Enable the STARTED and END events.
    // Event END generates an interrupt when the DMA has filled the
    // destination buffer with converted data.
    saadc_registers->INTENSET =
        SAADC_INTEN_STARTED_Msk     |
        SAADC_INTEN_END_Msk         |
//      SAADC_INTEN_DONE_Msk        |       // debug only.
//      SAADC_INTEN_RESULTDONE_Msk  |       // debug only.
        SAADC_INTEN_STOPPED_Msk     ;

    /* In order to receive the event EVENTS_END the MAXCNT size must equal
     * the number of channels being converted. Therefore use the channel_count
     * and not the destination_length for the MAXCNT value.
     * This works well for non-buffered low-latency requirements when using
     * the double buffered approach (setting the buffer on EVENTS_STARTED).
     * If accumulated long chains of conversions are desired then a different
     * approach might be better.
     */
    saadc_registers->RESULT.MAXCNT = channel_conversion.channel_count;
    saadc_registers->RESULT.PTR    = reinterpret_cast<uintptr_t>(destination_pointer);
    saadc_instance_0.sample_data_pointer = destination_pointer;

    NVIC_ClearPendingIRQ(saadc_instance_0.irq_type);
    NVIC_EnableIRQ(saadc_instance_0.irq_type);

    if (event_register == nullptr)
    {
        // The PPI channel for triggering the SAADC was previously allocated.
        // Insure that it is disabled since the client is specifying that the
        // conversion start with this function call. Don't have a second or
        // interfering trigger start the conversion.
        if (saadc_instance_0.ppi_trigger != ppi_channel_invalid)
        {
            ppi_channel_disable(saadc_instance_0.ppi_trigger);
        }
        saadc_registers->TASKS_START = 1u;
    }
    else
    {
        // The client is requesting that the SAADC begin sampling based on
        // a peripheral generated event.
        // If the channel has not been allocated, allocate and associate it.
        if (saadc_instance_0.ppi_trigger == ppi_channel_invalid)
        {
            saadc_instance_0.ppi_trigger = ppi_channel_allocate(
                &saadc_registers->TASKS_START, event_register, nullptr);

            logger::instance().debug("ppi trigger channel: %u",
                                     saadc_instance_0.ppi_trigger);
        }
        else
        {
            // Even if already allocated, binding the event and task does no
            // harm and insures the association is correct.
            ppi_channel_bind_task(saadc_instance_0.ppi_trigger, &saadc_registers->TASKS_START);
            ppi_channel_bind_event(saadc_instance_0.ppi_trigger, event_register);
        }

        ppi_channel_enable(saadc_instance_0.ppi_trigger);
    }
}

void saadc_queue_conversion_buffer(int16_t* destination_pointer,
                                   uint16_t destination_length)
{
    (void)destination_length;
    NRF_SAADC_Type *saadc_registers = saadc_instance_0.saadc_registers;

    ASSERT(destination_pointer);
    ASSERT(saadc_registers->RESULT.MAXCNT <= destination_length);

    saadc_registers->RESULT.PTR = reinterpret_cast<uintptr_t>(destination_pointer);
}

void saadc_conversion_stop(void)
{
    if (not saadc_is_enabled(&saadc_instance_0))
    {
        // Warn that the SAADC is not enabled.
        // Continue generating the STOP event; the client may be relying on it.
        logger::instance().warn("saadc_conversion_stop(): SAADC not enabled");
    }

    NRF_SAADC_Type *saadc_registers = saadc_instance_0.saadc_registers;

    // Disarm the trigger so that the triggering event does not restart the
    // conversions; saadc_conversion_start() enables it again.
    if (saadc_instance_0.ppi_trigger != ppi_channel_invalid)
    {
        ppi_channel_disable(saadc_instance_0.ppi_trigger);
    }

    saadc_registers->INTENCLR   = interrupts_clear_all;
    saadc_registers->INTENSET   = SAADC_INTEN_STOPPED_Msk;
    saadc_registers->TASKS_STOP = 1u;
}

struct saadc_conversion_info_t saadc_conversion_info(void)
{
    saadc_conversion_info_t channel_conversion = {
        .time_usec     = 0u,
        .channel_count = 0u
    };

    for (saadc_input_channel_t input_channel = 0u;
         input_channel < SAADC_INPUT_COUNT; ++input_channel)
    {
        if (saadc_input_is_enabled(input_channel))
        {
            channel_conversion.channel_count += 1u;

            NRF_SAADC_Type *saadc_registers = saadc_instance_0.saadc_registers;
            uint32_t const config = saadc_registers->CH[input_channel].CONFIG;

            enum saadc_tacq_t const t_acq = static_cast<enum saadc_tacq_t>(
                (config & SAADC_CH_CONFIG_TACQ_Msk) >> SAADC_CH_CONFIG_TACQ_Pos);

            channel_conversion.time_usec += t_acq_usec(t_acq) + t_acq_conv;
        }
    }

    return channel_conversion;
}

/// @return The CH[].LIMIT register value: LOW in bits 0-15, HIGH in 16-31.
static uint32_t saadc_make_limits(int16_t limit_lower, int16_t limit_upper)
{
    uint32_t limits = static_cast<uint16_t>(limit_upper);
    limits <<= 16u;
    limits |= static_cast<uint16_t>(limit_lower);
    return limits;
}

/// The INTEN bit of the channel's lower limit event: each channel has a
/// LIMITH and a LIMITL bit, from CH0LIMITH upward.
static uint32_t saadc_limit_lower_interrupt(saadc_input_channel_t input_channel)
{
    return 1u << (SAADC_INTENSET_CH0LIMITL_Pos + (input_channel * 2u));
}

/// The INTEN bit of the channel's upper limit event.
static uint32_t saadc_limit_upper_interrupt(saadc_input_channel_t input_channel)
{
    return 1u << (SAADC_INTENSET_CH0LIMITH_Pos + (input_channel * 2u));
}

void saadc_enable_limits_event(saadc_input_channel_t    input_channel,
                               int16_t                  limit_lower,
                               int16_t                  limit_upper)
{
    ASSERT(input_channel < SAADC_INPUT_COUNT);

    uint32_t const limits             = saadc_make_limits(limit_lower, limit_upper);
    uint32_t const limit_lower_enable = saadc_limit_lower_interrupt(input_channel);
    uint32_t const limit_upper_enable = saadc_limit_upper_interrupt(input_channel);

    NRF_SAADC_Type *saadc_registers = saadc_instance_0.saadc_registers;

    // INTENCLR and INTENSET read back the enabled interrupts: write only the
    // bits to change.
    saadc_registers->INTENCLR = (limit_lower_enable | limit_upper_enable);
    saadc_registers->CH[input_channel].LIMIT = limits;

    if (limit_lower == INT16_MIN)           // INT16_MIN: -32768, 0x8000
    {
        saadc_registers->INTENSET = limit_upper_enable;
    }
    else if (limit_upper == INT16_MAX)      // INT16_MAX:  32767, 0x7FFF
    {
        saadc_registers->INTENSET = limit_lower_enable;
    }
    else
    {
        saadc_registers->INTENSET = (limit_lower_enable | limit_upper_enable);
    }
}

void saadc_enable_lower_limit_event(saadc_input_channel_t input_channel, int16_t limit_lower)
{
    saadc_enable_limits_event(input_channel, limit_lower, INT16_MAX);
}

void saadc_enable_upper_limit_event(saadc_input_channel_t input_channel, int16_t limit_upper)
{
    saadc_enable_limits_event(input_channel, INT16_MIN, limit_upper);
}

void saadc_disable_limit_event(saadc_input_channel_t input_channel)
{
    ASSERT(input_channel < SAADC_INPUT_COUNT);
    uint32_t const limits             = saadc_make_limits(INT16_MIN, INT16_MAX);
    uint32_t const limit_lower_enable = saadc_limit_lower_interrupt(input_channel);
    uint32_t const limit_upper_enable = saadc_limit_upper_interrupt(input_channel);

    NRF_SAADC_Type *saadc_registers = saadc_instance_0.saadc_registers;

    saadc_registers->INTENCLR = (limit_lower_enable | limit_upper_enable);
    saadc_registers->CH[input_channel].LIMIT = limits;
}

struct saadc_limits_t saadc_get_channel_limits(saadc_input_channel_t input_channel)
{
    ASSERT(input_channel < SAADC_INPUT_COUNT);
    NRF_SAADC_Type *saadc_registers = saadc_instance_0.saadc_registers;

    uint32_t const limits = saadc_registers->CH[input_channel].LIMIT;

    struct saadc_limits_t const limit_pair = {
        .lower = static_cast<int16_t>(limits >>  0u),
        .upper = static_cast<int16_t>(limits >> 16u),
    };

    return limit_pair;
}

bool saadc_conversion_in_progress(void)
{
    NRF_SAADC_Type *saadc_registers = saadc_instance_0.saadc_registers;
    return bool(saadc_registers->STATUS & SAADC_STATUS_STATUS_Busy);
}

static void irq_handler_saadc(struct saadc_control_block_t* saadc_control)
{
    NRF_SAADC_Type *saadc_registers = saadc_control->saadc_registers;
    logger& logger = logger::instance();

    if (saadc_registers->EVENTS_STARTED)
    {
        // If the PPI channel saadc_instance_0.ppi_sample were not used
        // saadc_registers->TASKS_SAMPLE = 1u; would be required here.
        saadc_clear_event_register(&saadc_registers->EVENTS_STARTED);

        union saadc_event_info_t const event_info = {
            .conversion = {
                .data   = reinterpret_cast<int16_t const*>(saadc_registers->RESULT.PTR),
                .length = static_cast<uint16_t>(saadc_registers->RESULT.AMOUNT),
            }
        };

        saadc_control->handler(saadc_event_conversion_started,
                               &event_info,
                               saadc_control->context);
    }

    if (saadc_registers->EVENTS_END)
    {
        saadc_clear_event_register(&saadc_registers->EVENTS_END);

        union saadc_event_info_t const event_info = {
            .conversion = {
                .data   = saadc_instance_0.sample_data_pointer,
                .length = static_cast<uint16_t>(saadc_registers->RESULT.AMOUNT),
            }
        };

        saadc_control->handler(saadc_event_conversion_complete,
                               &event_info,
                               saadc_control->context);

        saadc_instance_0.sample_data_pointer =
            reinterpret_cast<int16_t *>(saadc_registers->RESULT.PTR);
    }

    if (saadc_registers->EVENTS_DONE)
    {
        saadc_clear_event_register(&saadc_registers->EVENTS_DONE);
    }

    if (saadc_registers->EVENTS_RESULTDONE)
    {
        saadc_clear_event_register(&saadc_registers->EVENTS_RESULTDONE);
    }

    if (saadc_registers->EVENTS_CALIBRATEDONE)
    {
        saadc_clear_event_register(&saadc_registers->EVENTS_CALIBRATEDONE);
        logger.debug("IRQ: EVENTS_CALIBRATEDONE");
        saadc_control->handler(saadc_event_calibration_complete,
                               nullptr,
                               saadc_control->context);
    }

    if (saadc_registers->EVENTS_STOPPED)
    {
        saadc_clear_event_register(&saadc_registers->EVENTS_STOPPED);

        union saadc_event_info_t const event_info = {
            .conversion = {
                .data   = reinterpret_cast<int16_t const*>(saadc_registers->RESULT.PTR),
                .length = static_cast<uint16_t>(saadc_registers->RESULT.AMOUNT),
            }
        };

        logger.debug("IRQ: EVENTS_STOPPED: data: 0x%p, length: %u",
                     event_info.conversion.data,
                     event_info.conversion.length);

        saadc_control->handler(saadc_event_conversion_stop,
                               &event_info,
                               saadc_control->context);

        saadc_instance_0.sample_data_pointer = nullptr;
    }

    for (saadc_input_channel_t input_channel = 0u;
         input_channel < SAADC_INPUT_COUNT; ++input_channel)
    {
        if (saadc_registers->EVENTS_CH[input_channel].LIMITL)
        {
            saadc_clear_event_register(&saadc_registers->EVENTS_CH[input_channel].LIMITL);
            logger.debug("IRQ: LIMITL[%u]: 0x%08x", input_channel,
                         saadc_registers->CH[input_channel].LIMIT);

            union saadc_event_info_t const event_info = {
                .limits_exceeded = {
                    .input_channel = input_channel
                }
            };

            saadc_control->handler(saadc_event_limit_lower,
                                   &event_info,
                                   saadc_control->context);
        }

        if (saadc_registers->EVENTS_CH[input_channel].LIMITH)
        {
            saadc_clear_event_register(&saadc_registers->EVENTS_CH[input_channel].LIMITH);
            logger.debug("IRQ: LIMITH[%u]: 0x%08x", input_channel,
                         saadc_registers->CH[input_channel].LIMIT);

            union saadc_event_info_t const event_info = {
                .limits_exceeded = {
                    .input_channel = input_channel
                }
            };

            saadc_control->handler(saadc_event_limit_upper,
                                   &event_info,
                                   saadc_control->context);
        }
    }
}
