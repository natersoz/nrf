/**
 * @file pwm.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 *
 * Implement the Nordic Pulse Width Modulation (PWM) peripheral.
 *
 */

#include <iterator>
#include <nrf52.h>
#include <nrf52_bitfields.h>

#include "pwm.h"
#include "logger.h"
#include "nordic_critical_section.h"
#include "arm_utilities.h"
#include "project_assert.h"

// PWM0_IRQn, PWM1_IRQn, PWM2_IRQn
// NRF_PWM0_BASE, NRF_PWM1_BASE, NRF_PWM2_BASE
struct pwm_addr_irq_pair_t
{
    uintptr_t const base_address;
    IRQn_Type const irq_no;
};

// PWM[N]_IRQHandler interrupt vector handlers are weakly defined in
// gcc-arm/gcc_startup_nrf52.s, and
static constexpr pwm_addr_irq_pair_t pwm_add_irq_pairs[] = {
    {.base_address = NRF_PWM0_BASE, .irq_no = PWM0_IRQn},
    {.base_address = NRF_PWM1_BASE, .irq_no = PWM1_IRQn},
    {.base_address = NRF_PWM2_BASE, .irq_no = PWM2_IRQn},
};

/**
 * @struct pwm_control_block_t
 */
struct pwm_control_block_t
{
    NRF_PWM_Type*       const pwm_registers;
    IRQn_Type const     irq_no;
    pwm_event_handler_t handler;    /// The user supplied callback function.
    void*               context;    /// The user supplied context.

    ~pwm_control_block_t()                                     = default;
    pwm_control_block_t()                                      = delete;
    pwm_control_block_t(pwm_control_block_t const&)            = delete;
    pwm_control_block_t(pwm_control_block_t &&)                = delete;
    pwm_control_block_t& operator=(pwm_control_block_t const&) = delete;
    pwm_control_block_t& operator=(pwm_control_block_t&&)      = delete;

    pwm_control_block_t(uintptr_t base_address, IRQn_Type irq_no_)
    :   pwm_registers(reinterpret_cast<NRF_PWM_Type *>(base_address)),
        irq_no(irq_no_),
        handler(nullptr),
        context(nullptr)
    {
    }
};

static void irq_handler_pwm(struct pwm_control_block_t* pwm_control);

static struct pwm_control_block_t pwm_instance_0(NRF_PWM0_BASE, PWM0_IRQn);
static struct pwm_control_block_t* const pwm_instance_ptr_0 = &pwm_instance_0;

extern "C" void PWM0_IRQHandler(void)
{
    irq_handler_pwm(&pwm_instance_0);
}

static struct pwm_control_block_t pwm_instance_1(NRF_PWM1_BASE, PWM1_IRQn);
static struct pwm_control_block_t* const pwm_instance_ptr_1 = &pwm_instance_1;

extern "C" void PWM1_IRQHandler(void)
{
    irq_handler_pwm(&pwm_instance_1);
}

static struct pwm_control_block_t pwm_instance_2(NRF_PWM2_BASE, PWM2_IRQn);
static struct pwm_control_block_t* const pwm_instance_ptr_2 = &pwm_instance_2;

extern "C" void PWM2_IRQHandler(void)
{
    irq_handler_pwm(&pwm_instance_2);
}

static struct pwm_control_block_t* const pwm_instances[] =
{
    pwm_instance_ptr_0,
    pwm_instance_ptr_1,
    pwm_instance_ptr_2,
};

static struct pwm_control_block_t* pwm_control_block(pwm_port_t pwm_port)
{
    if (pwm_port < std::size(pwm_instances))
    {
        return pwm_instances[pwm_port];
    }
    else
    {
        return nullptr;
    }
}

/**
 * See nRF52 Section 15.8.1 Peripheral Interface, Interrupt clearing
 * Clearing an interrupt may take 4 cycles. Read the register to insure the
 * interrupt is cleared before exiting the ISR.
 */
static void pwm_clear_event_register(uint32_t volatile* pwm_register)
{
    *pwm_register = 0u;
    volatile uint32_t dummy = *pwm_register;
    (void) dummy;
}

bool pwm_is_enabled(pwm_port_t pwm_port)
{
    struct pwm_control_block_t* const pwm_control = pwm_control_block(pwm_port);
    return pwm_control ? bool(pwm_control->pwm_registers->ENABLE) : false;
}

enum pwm_result_t pwm_enable(pwm_port_t pwm_port, bool enable)
{
    struct pwm_control_block_t* const pwm_control = pwm_control_block(pwm_port);
    if (pwm_control == nullptr)
    {
        // The PWM port being initialized is out of range.
        return pwm_result_port_out_of_range;
    }

    pwm_control->pwm_registers->ENABLE = enable;
    return pwm_result_success;
}

enum pwm_result_t pwm_init(pwm_port_t        pwm_port,
                           enum pwm_mode_t   pwm_mode,
                           uint8_t           pwm_prescaler,
                           uint16_t          pwm_counter_max,
                           gpio_pin_t const* gpio_pins,
                           pwm_channel_t     pwm_channel_count)
{
    struct pwm_control_block_t* const pwm_control = pwm_control_block(pwm_port);
    if (pwm_control == nullptr)
    {
        // The PWM port being initialized is out of range.
        return pwm_result_port_out_of_range;
    }

    if (pwm_is_enabled(pwm_port))
    {
        // Attempting to init a PWM port already in use.
        return pwm_result_invalid_state;
    }

    if (pwm_channel_count >= std::size(pwm_control->pwm_registers->PSEL.OUT))
    {
        // The number of PWM channels being initialized is out of range.
        return pwm_result_channel_out_of_range;
    }

    pwm_control->handler = nullptr;
    pwm_control->context = nullptr;

    for (pwm_channel_t channel = 0u; channel < pwm_channel_count; ++channel)
    {
        uint32_t const gpio_pin = gpio_pins[channel];
        pwm_control->pwm_registers->PSEL.OUT[channel] = gpio_pin << PWM_PSEL_OUT_PIN_Pos;
    }

    pwm_control->pwm_registers->COUNTERTOP  = pwm_counter_max;
    pwm_control->pwm_registers->MODE        = (pwm_mode == pwm_mode_up)
        ? (PWM_MODE_UPDOWN_Up        << PWM_MODE_UPDOWN_Pos)
        : (PWM_MODE_UPDOWN_UpAndDown << PWM_MODE_UPDOWN_Pos);
    pwm_control->pwm_registers->LOOP        = (PWM_LOOP_CNT_Disabled << PWM_LOOP_CNT_Pos);
    pwm_control->pwm_registers->PRESCALER   = pwm_prescaler;

    pwm_control->pwm_registers->INTENCLR = UINT32_MAX;
    pwm_clear_event_register(&pwm_control->pwm_registers->EVENTS_SEQEND[0]);
    pwm_clear_event_register(&pwm_control->pwm_registers->EVENTS_SEQEND[1]);
    pwm_clear_event_register(&pwm_control->pwm_registers->EVENTS_STOPPED);

    pwm_enable(pwm_port, true);

    // NVIC_SetPriority(pwm_control->irq_type, spi_config->irq_priority);
    NVIC_ClearPendingIRQ(pwm_control->irq_no);

//  pwm_control->transfer_in_progress = false;

    return pwm_result_success;
}

enum pwm_result_t pwm_deinit(pwm_port_t pwm_port)
{
    struct pwm_control_block_t* const pwm_control = pwm_control_block(pwm_port);
    if (pwm_control == nullptr)
    {
        // The PWM port being initialized is out of range.
        return pwm_result_port_out_of_range;
    }

    if (not pwm_is_enabled(pwm_port))
    {
        // Attempting to init a PWM port already in use.
        return pwm_result_invalid_state;
    }

    pwm_stop(pwm_port);

    NRF_PWM_Type* const pwm_registers = pwm_control->pwm_registers;

    pwm_registers->ENABLE = (PWM_ENABLE_ENABLE_Disabled << PWM_ENABLE_ENABLE_Pos);
    NVIC_DisableIRQ(pwm_control->irq_no);
    NVIC_ClearPendingIRQ(pwm_control->irq_no);

    pwm_control->handler = nullptr;
    pwm_control->context = nullptr;

    return pwm_result_success;
}

enum pwm_result_t pwm_waveform_start(pwm_port_t          pwm_port,
                                     pwm_event_handler_t pwm_event_handler)
{
    struct pwm_control_block_t* const pwm_control = pwm_control_block(pwm_port);
    if (pwm_control == nullptr)
    {
        // The PWM port being initialized is out of range.
        return pwm_result_port_out_of_range;
    }

    pwm_control->handler = pwm_event_handler;
    return pwm_result_success;
}

static void irq_handler_pwm(struct pwm_control_block_t* const pwm_control)
{
    if (pwm_control->pwm_registers->EVENTS_SEQEND[0])
    {
        pwm_clear_event_register(&pwm_control->pwm_registers->EVENTS_SEQEND[0]);
        // finish_transfer(pwm_control);
    }
    if (pwm_control->pwm_registers->EVENTS_SEQEND[1])
    {
        pwm_clear_event_register(&pwm_control->pwm_registers->EVENTS_SEQEND[1]);

    }
}
