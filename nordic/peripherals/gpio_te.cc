/**
 * @file gpio_te.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "gpio_te.h"
#include "gpio.h"
#include "logger.h"
#include "nrf_cmsis.h"
#include "nordic_critical_section.h"
#include "arm_utilities.h"
#include "project_assert.h"

#include <iterator>
#include <cstddef>

enum gpio_te_mode_t
{
    gpio_to_mode_disable        = 0u,
    gpio_to_mode_event          = 1u,
    gpio_to_mode_task           = 3u,
};

static size_t const config_count   = std::size(reinterpret_cast<NRF_GPIOTE_Type *>(NRF_GPIOTE_BASE)->CONFIG);
static size_t const event_in_count = std::size(reinterpret_cast<NRF_GPIOTE_Type *>(NRF_GPIOTE_BASE)->EVENTS_IN);
static size_t const task_out_count = std::size(reinterpret_cast<NRF_GPIOTE_Type *>(NRF_GPIOTE_BASE)->TASKS_OUT);
static size_t const task_clr_count = std::size(reinterpret_cast<NRF_GPIOTE_Type *>(NRF_GPIOTE_BASE)->TASKS_CLR);
static size_t const task_set_count = std::size(reinterpret_cast<NRF_GPIOTE_Type *>(NRF_GPIOTE_BASE)->TASKS_SET);

// Unfortunately the sizes above do not resolve at compile time.
// Likely due to their volatile type nature.
// Set the channel count here and check it at run time against the others.
static constexpr gpio_te_channel_t const gpio_te_channel_count = 8u;
static_assert(gpio_te_channel_count <= 8u, "allocated_tasks, allocated_events hold 8 channels");

// The maximum number of NRF GPIO pins that can be accessed within a GPIO port.
static constexpr gpio_pin_t const gpio_pin_limit = 32u;

struct gpio_te_control_block_t
{
    /// Pointer to the GPIO TE peripheral instance registers.
    NRF_GPIOTE_Type* const gpio_te_registers;
    NRF_GPIO_Type*   const gpio_registers;

    /**
     * GPIO TE peripheral instance IRQ number.
     * Since there is only one GPIO TE per SoC, this is set to GPIOTE_IRQn.
     */
    IRQn_Type const irq_type;

    /// The number of GPIO TE channels available on the device.
    gpio_te_channel_t const channel_count;

    /// Is the GPIO TE module initialized? true if so, false if not.
    bool initialized;

    /**
     * @{
     * The channels allocated as tasks and as events, one bit per channel.
     * Allocation is kept here rather than read back from CONFIG.MODE, since
     * disabling a channel clears its MODE.
     */
    uint8_t allocated_tasks;
    uint8_t allocated_events;
    /** @} */

    /**
     * @{
     * Each GPIO TE channel is allocated a event callback handler and a context
     * since each pin and its event are independent of each other and occur for
     * different reasons.
     */
    gpio_te_pin_event_handler_t     pin_event_handlers[gpio_te_channel_count];
    void*                           pin_event_contexts[gpio_te_channel_count];
    /** @} */

    /**
     * @{
     * The PORT event handler and stored user context.
     */
    gpio_te_port_event_handler_t    port_event_handler;
    void*                           port_event_context;
    /** @} */
};

static struct gpio_te_control_block_t gpio_te_instance_0 =
{
    .gpio_te_registers      = reinterpret_cast<NRF_GPIOTE_Type *>(NRF_GPIOTE_BASE),
    .gpio_registers         = reinterpret_cast<NRF_GPIO_Type *>(NRF_P0_BASE),
    .irq_type               = GPIOTE_IRQn,
    .channel_count          = gpio_te_channel_count,
    .initialized            = false,
    .allocated_tasks        = 0u,
    .allocated_events       = 0u,

    .pin_event_handlers     = {nullptr},
    .pin_event_contexts     = {nullptr},

    .port_event_handler     = nullptr,
    .port_event_context     = nullptr,
};

static void irq_handler_gpio_te(struct gpio_te_control_block_t* gpio_te_control);

extern "C" void GPIOTE_IRQHandler(void)
{
    irq_handler_gpio_te(&gpio_te_instance_0);
}

static void gpio_te_clear_event_register(uint32_t volatile* gpio_te_register)
{
    *gpio_te_register = 0u;
    volatile uint32_t dummy = *gpio_te_register;
    (void) dummy;
}

void gpio_te_init(uint8_t irq_priority)
{
    // If the module GPIO TE channel count value does not match the
    // Nordic peripheral count values then catch it here.
    // If it fails compilation is likely an NRF51 device.
    ASSERT(gpio_te_channel_count == config_count);
    ASSERT(gpio_te_channel_count == event_in_count);
    ASSERT(gpio_te_channel_count == task_out_count);
    ASSERT(gpio_te_channel_count == task_clr_count);
    ASSERT(gpio_te_channel_count == task_set_count);

    ASSERT(interrupt_priority_is_valid(irq_priority));

    if (gpio_te_instance_0.initialized)
    {
        // Already initialized, for instance by a driver (SPIS anomaly 109);
        // keep the allocated channels and only set the priority.
        NVIC_SetPriority(gpio_te_instance_0.irq_type, irq_priority);
        return;
    }

    gpio_te_instance_0.initialized = true;

    // Disable all interrupts.
    gpio_te_instance_0.gpio_te_registers->INTENCLR = UINT32_MAX;

    // Clear the port event.
    // Also clears port_event_handler, port_event_context.
    gpio_te_port_disable();

    // Clear all gpio te channel events, configuration and allocations,
    // pin_event_handlers[] and pin_event_contexts[].
    for (gpio_te_channel_t channel = 0u; channel < gpio_te_instance_0.channel_count; ++channel)
    {
        gpio_te_channel_disable(channel);
        gpio_te_instance_0.gpio_te_registers->CONFIG[channel] = 0u;
        gpio_te_instance_0.pin_event_handlers[channel] = nullptr;
        gpio_te_instance_0.pin_event_contexts[channel] = nullptr;
    }
    gpio_te_instance_0.allocated_tasks  = 0u;
    gpio_te_instance_0.allocated_events = 0u;

    NVIC_SetPriority(gpio_te_instance_0.irq_type, irq_priority);
    NVIC_ClearPendingIRQ(gpio_te_instance_0.irq_type);
    NVIC_EnableIRQ(gpio_te_instance_0.irq_type);

    logger::instance().debug("channel count: %u", gpio_te_instance_0.channel_count);
}

bool gpio_te_is_initialized(void)
{
    return gpio_te_instance_0.initialized;
}

void gpio_te_port_enable(gpio_te_port_event_handler_t   port_event_handler,
                         void*                          port_context,
                         bool                           latched_detection)
{
    gpio_te_instance_0.port_event_handler = port_event_handler;
    gpio_te_instance_0.port_event_context = port_context;

    uint32_t const detect_mode = latched_detection ?
        (GPIO_DETECTMODE_DETECTMODE_LDETECT << GPIO_DETECTMODE_DETECTMODE_Pos) :
        (GPIO_DETECTMODE_DETECTMODE_Default << GPIO_DETECTMODE_DETECTMODE_Pos) ;

    gpio_te_instance_0.gpio_te_registers->INTENCLR = GPIOTE_INTENSET_PORT_Msk;
    gpio_te_instance_0.gpio_registers->DETECTMODE  = detect_mode;
    gpio_te_clear_event_register(&gpio_te_instance_0.gpio_te_registers->EVENTS_PORT);
    gpio_te_instance_0.gpio_te_registers->INTENSET = GPIOTE_INTENSET_PORT_Msk;

    // LATCH is left as it is: a pin that already matches its SENSE level
    // cannot be cleared from LATCH, and with DETECTMODE LDETECT it would hold
    // DETECT high so that no PORT event ever occurs. Have the interrupt handler
    // report such pins now.
    if (gpio_te_instance_0.gpio_registers->LATCH != 0u)
    {
        NVIC_SetPendingIRQ(gpio_te_instance_0.irq_type);
    }
}

void gpio_te_port_disable(void)
{
    gpio_te_instance_0.gpio_te_registers->INTENCLR = GPIOTE_INTENSET_PORT_Msk;
    gpio_te_clear_event_register(&gpio_te_instance_0.gpio_te_registers->EVENTS_PORT);

    gpio_te_instance_0.port_event_handler = nullptr;
    gpio_te_instance_0.port_event_context = nullptr;
}

static uint8_t channel_mask(gpio_te_channel_t channel)
{
    return static_cast<uint8_t>(1u << channel);
}

bool gpio_te_channel_is_allocated(gpio_te_channel_t channel)
{
    return gpio_te_channel_is_allocated_as_task(channel) or
           gpio_te_channel_is_allocated_as_event(channel);
}

bool gpio_te_channel_is_free(gpio_te_channel_t channel)
{
    return not gpio_te_channel_is_allocated(channel);
}

bool gpio_te_channel_is_allocated_as_task(gpio_te_channel_t channel)
{
    ASSERT(channel < gpio_te_instance_0.channel_count);
    return bool(gpio_te_instance_0.allocated_tasks & channel_mask(channel));
}

bool gpio_te_channel_is_allocated_as_event(gpio_te_channel_t channel)
{
    ASSERT(channel < gpio_te_instance_0.channel_count);
    return bool(gpio_te_instance_0.allocated_events & channel_mask(channel));
}

/// Find a free channel; the caller holds a critical section.
static gpio_te_channel_t gpio_te_channel_find_free(void)
{
    for (gpio_te_channel_t channel = 0u; channel < gpio_te_instance_0.channel_count; ++channel)
    {
        if (gpio_te_channel_is_free(channel))
        {
            return channel;
        }
    }
    return gpio_te_channel_invalid;
}

gpio_te_channel_t gpio_te_allocate_channel_task(
    gpio_pin_t                 pin_no,
    enum gpio_te_polarity_t    polarity,
    enum gpio_te_output_init_t initial_output)
{
    ASSERT(pin_no         < gpio_pin_limit);
    ASSERT(polarity       < gpio_te_polarity_limit);
    ASSERT(initial_output < gpio_te_output_init_limit);

    nordic::auto_critical_section critical_section;

    gpio_te_channel_t const channel = gpio_te_channel_find_free();
    if (channel != gpio_te_channel_invalid)
    {
        uint32_t const config =
            (GPIOTE_CONFIG_MODE_Task               << GPIOTE_CONFIG_MODE_Pos)     |
            (static_cast<uint32_t>(pin_no)         << GPIOTE_CONFIG_PSEL_Pos)     |
            (static_cast<uint32_t>(polarity)       << GPIOTE_CONFIG_POLARITY_Pos) |
            (static_cast<uint32_t>(initial_output) << GPIOTE_CONFIG_OUTINIT_Pos)  |
            0u;

        gpio_te_instance_0.gpio_te_registers->CONFIG[channel] = config;
        gpio_te_instance_0.allocated_tasks |= channel_mask(channel);
    }

    return channel;
}

gpio_te_channel_t gpio_te_allocate_channel_event(
    gpio_pin_t                  pin_no,
    enum gpio_te_polarity_t     polarity,
    gpio_te_pin_event_handler_t pin_event_handler,
    void*                       pin_context)
{
    ASSERT(pin_no   < gpio_pin_limit);
    ASSERT(polarity < gpio_te_polarity_limit);

    // An interrupt context only makes sense if there is a handler.
    if (pin_context) { ASSERT(pin_event_handler); }

    nordic::auto_critical_section critical_section;

    gpio_te_channel_t const channel = gpio_te_channel_find_free();
    if (channel != gpio_te_channel_invalid)
    {
        uint32_t const config =
            (GPIOTE_CONFIG_MODE_Event           << GPIOTE_CONFIG_MODE_Pos)     |
            (static_cast<uint32_t>(pin_no)      << GPIOTE_CONFIG_PSEL_Pos)     |
            (static_cast<uint32_t>(polarity)    << GPIOTE_CONFIG_POLARITY_Pos) |
            0u;

        gpio_te_instance_0.pin_event_handlers[channel] = pin_event_handler;
        gpio_te_instance_0.pin_event_contexts[channel] = pin_context;

        gpio_te_instance_0.gpio_te_registers->CONFIG[channel] = config;
        gpio_te_clear_event_register(&gpio_te_instance_0.gpio_te_registers->EVENTS_IN[channel]);
        gpio_te_instance_0.allocated_events |= channel_mask(channel);
    }

    return channel;
}

void gpio_te_channel_release(gpio_te_channel_t channel)
{
    ASSERT(gpio_te_channel_is_allocated(channel));

    nordic::auto_critical_section critical_section;

    gpio_te_channel_disable(channel);
    gpio_te_instance_0.gpio_te_registers->CONFIG[channel] = 0u;

    gpio_te_instance_0.pin_event_handlers[channel] = nullptr;
    gpio_te_instance_0.pin_event_contexts[channel] = nullptr;

    gpio_te_instance_0.allocated_tasks  &= static_cast<uint8_t>(~channel_mask(channel));
    gpio_te_instance_0.allocated_events &= static_cast<uint8_t>(~channel_mask(channel));
}

gpio_pin_t gpio_te_channel_get_pin(gpio_te_channel_t channel)
{
    ASSERT(channel < gpio_te_instance_0.channel_count);

    if (gpio_te_channel_is_allocated(channel))
    {
        uint32_t const config = gpio_te_instance_0.gpio_te_registers->CONFIG[channel];
        gpio_pin_t const pin_no = static_cast<gpio_pin_t> (
            (config & GPIOTE_CONFIG_PSEL_Msk) >> GPIOTE_CONFIG_PSEL_Pos);
        return pin_no;
    }
    else
    {
        // If the channel is not allocated then the pin cannot be known.
        return static_cast<gpio_pin_t>(-1);
    }
}

void gpio_te_channel_enable_task(gpio_te_channel_t channel)
{
    ASSERT(gpio_te_channel_is_allocated_as_task(channel));

    gpio_te_channel_disable(channel);

    // Set the configuration for the channel to 'task'.
    // Interrupts are not enabled for GPIO TE task channels.
    gpio_te_instance_0.gpio_te_registers->CONFIG[channel] |=
        (GPIOTE_CONFIG_MODE_Task << GPIOTE_CONFIG_MODE_Pos);
}

void gpio_te_channel_enable_event(gpio_te_channel_t channel)
{
    ASSERT(gpio_te_channel_is_allocated_as_event(channel));

    gpio_te_channel_disable(channel);

    // Set the configuration for the channel to 'event'.
    gpio_te_instance_0.gpio_te_registers->CONFIG[channel] |=
        (GPIOTE_CONFIG_MODE_Event << GPIOTE_CONFIG_MODE_Pos);

    if (gpio_te_instance_0.pin_event_handlers[channel])
    {
        // Enable the channel interrupt for events if there is a
        // event handler associated with the channel.
        gpio_te_instance_0.gpio_te_registers->INTENSET =
            (GPIOTE_INTENSET_IN0_Msk << channel);
    }
}

void gpio_te_channel_disable(gpio_te_channel_t channel)
{
    ASSERT(channel < gpio_te_instance_0.channel_count);

    // Clear the mode for the channel; the channel stays allocated.
    gpio_te_instance_0.gpio_te_registers->CONFIG[channel] &= ~GPIOTE_CONFIG_MODE_Msk;

    // Disable the event interrupt. Do it even if its allocated a task.
    gpio_te_instance_0.gpio_te_registers->INTENCLR =
        (GPIOTE_INTENCLR_IN0_Msk << channel);

    // Clear events which may have been queued.
    gpio_te_clear_event_register(&gpio_te_instance_0.gpio_te_registers->EVENTS_IN[channel]);
}

uint32_t volatile* gpio_te_channel_get_task_out(gpio_te_channel_t channel)
{
    ASSERT(channel < gpio_te_instance_0.channel_count);
    return &gpio_te_instance_0.gpio_te_registers->TASKS_OUT[channel];
}

uint32_t volatile* gpio_te_channel_get_task_clr(gpio_te_channel_t channel)
{
    ASSERT(channel < gpio_te_instance_0.channel_count);
    return &gpio_te_instance_0.gpio_te_registers->TASKS_CLR[channel];
}

uint32_t volatile* gpio_te_channel_get_task_set(gpio_te_channel_t channel)
{
    ASSERT(channel < gpio_te_instance_0.channel_count);
    return &gpio_te_instance_0.gpio_te_registers->TASKS_SET[channel];
}

uint32_t volatile* gpio_te_channel_get_event_in(gpio_te_channel_t channel)
{
    ASSERT(channel < gpio_te_instance_0.channel_count);
    return &gpio_te_instance_0.gpio_te_registers->EVENTS_IN[channel];
}

/**
 * The number of LATCH reads made by one call to port_event_process().
 * A pin whose input keeps changing while it is processed is reported again;
 * past this limit the remaining pins are left for the next interrupt.
 */
static constexpr unsigned int const port_event_pass_limit = 4u;

/**
 * Report the pins latched in LATCH to the PORT event handler.
 *
 * A LATCH bit cannot be cleared while its pin's input still matches the pin's
 * SENSE level, and with DETECTMODE LDETECT that bit holds DETECT high, so no
 * further PORT event can occur. Each latched pin therefore has its SENSE level
 * switched to the opposite level before its LATCH bit is cleared; the pin then
 * reports again when its input changes back.
 *
 * Only the bits read are cleared, so that a pin latched after LATCH was read
 * is not lost; it is read on the next pass.
 */
static void port_event_process(struct gpio_te_control_block_t* gpio_te_control)
{
    NRF_GPIO_Type* const gpio_registers = gpio_te_control->gpio_registers;

    for (unsigned int pass = 0u; pass < port_event_pass_limit; ++pass)
    {
        uint32_t const pins = gpio_registers->LATCH;
        if (pins == 0u)
        {
            return;
        }

        uint32_t pins_high = 0u;
        for (gpio_pin_t pin_no = 0u; pin_no < gpio_pin_limit; ++pin_no)
        {
            uint32_t const pin_mask = 1u << pin_no;
            if (pins & pin_mask)
            {
                enum gpio_sense_level_t const sense = gpio_get_sense_level(pin_no);
                if (sense == gpio_sense_high)
                {
                    pins_high |= pin_mask;
                    gpio_set_sense_level(pin_no, gpio_sense_low);
                }
                else if (sense == gpio_sense_low)
                {
                    gpio_set_sense_level(pin_no, gpio_sense_high);
                }
            }
        }

        gpio_registers->LATCH = pins;

        /*
         * Errata nRF52832 Rev2 [173]
         * GPIO: Writes to LATCH register take several CPU cycles to take effect.
         * A read right after the write returns the old value, which would
         * report these pins again, now against their switched SENSE levels.
         * Workaround: 3 dummy reads of LATCH between the write and the read.
         */
        for (unsigned int dummy_read = 0u; dummy_read < 3u; ++dummy_read)
        {
            uint32_t volatile const dummy = gpio_registers->LATCH;
            (void) dummy;
        }

        logger::instance().debug("GPIO TE event: port, pins: 0x%08x, high: 0x%08x",
                                 pins, pins_high);

        gpio_te_control->port_event_handler(pins,
                                            pins_high,
                                            gpio_te_control->port_event_context);
    }

    // Pins are still latched after the pass limit; with DETECTMODE LDETECT
    // DETECT stays high and gives no new PORT event, so process them on the
    // next interrupt.
    if (gpio_registers->LATCH != 0u)
    {
        NVIC_SetPendingIRQ(gpio_te_control->irq_type);
    }
}

static void irq_handler_gpio_te(struct gpio_te_control_block_t* gpio_te_control)
{
    logger &logger = logger::instance();

    if (gpio_te_control->gpio_te_registers->EVENTS_PORT)
    {
        gpio_te_clear_event_register(&gpio_te_control->gpio_te_registers->EVENTS_PORT);
    }

    // Also process LATCH without EVENTS_PORT: gpio_te_port_enable() and
    // port_event_process() pend this interrupt for pins already latched.
    if (gpio_te_control->port_event_handler and
        (gpio_te_control->gpio_te_registers->INTENSET & GPIOTE_INTENSET_PORT_Msk))
    {
        port_event_process(gpio_te_control);
    }

    // Only channels with their interrupt enabled are handled here; the
    // EVENTS_IN of an event channel used only through PPI is left alone.
    uint32_t const intenset = gpio_te_control->gpio_te_registers->INTENSET;
    for (gpio_te_channel_t channel = 0u; channel < gpio_te_control->channel_count; ++channel)
    {
        if ((intenset & (GPIOTE_INTENSET_IN0_Msk << channel)) and
            gpio_te_control->gpio_te_registers->EVENTS_IN[channel])
        {
            gpio_te_clear_event_register(
                &gpio_te_control->gpio_te_registers->EVENTS_IN[channel]);

            logger.debug("GPIO TE event: channel[%u]", channel);

            gpio_te_pin_event_handler_t const handler =
                gpio_te_control->pin_event_handlers[channel];
            if (handler)
            {
                handler(channel, gpio_te_control->pin_event_contexts[channel]);
            }
        }
    }
}


/**
 * The event will be generated on the rising edge of the DETECT signal.
 * See GPIO - General purpose input/output on page 111 for more information
 * about the DETECT signal.
 *
 * Putting the system into System ON IDLE while DETECT is high will not
 * cause DETECT to wake the system up again.
 * Make sure to clear all DETECT sources before entering sleep.
 *
 * If the LATCH register is used as a source,
 * if any bit in LATCH is still high after clearing all or part of the register
 * (for instance due to one of the PINx.DETECT signal still high),
 * a new rising edge will be generated on DETECT, see Pin configuration on page 111.
 *
 * Trying to put the system to System OFF while DETECT is high will cause a wakeup
 * from System OFF reset.
 * This feature is always enabled although the peripheral itself appears to be IDLE.
 * i.e. no clocks or other power intensive infrastructure have to be requested to
 * keep this feature enabled.
 *
 * This feature can therefore be used to wake up the CPU from a WFI or WFE type
 * sleep in System ON with all peripherals and the CPU idle,
 * i.e. lowest power consumption in System ON mode.
 *
 * In order to prevent spurious interrupts from the PORT event while configuring
 * the sources, the user shall first disable interrupts on the PORT event
 * (through INTENCLR.PORT), then configure the sources (PIN_CNF[n].SENSE),
 * clear any potential event that could have occurred during configuration
 * (write '1' to EVENTS_PORT), and finally enable interrupts (through INTENSET.PORT).
 */
