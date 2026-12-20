/**
 * @file pwm.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Perform transfers from the Nordic device acting as a SPI master using DMA.
 *
 * PWM Operation:
 * See Product Specification Section 47 PWM — Pulse width modulation
 * - PWM_CLK is 16 MHz, divided down by the prescaler [1, 128]
 *   in steps of powers of 2.
 * - There are 3 instances of the PWM peripheral [0, 1, 2].
 * - Each peripheral instance has 4 channels. Each PWM channel can drive a
 *   GPIO pin
 * - There is one common 15-bit counter with four compare channels.
 * Thus, all four channels will share the same period (PWM frequency),
 * but can have individual duty-cycle and polarity.

 */

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "gpio_pin.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef uint8_t pwm_port_t;
typedef uint8_t pwm_channel_t;

enum pwm_event_type_t
{
    pwm_event_ready,
    pwm_waveform_complete,
};

struct pwm_event_t
{
    enum pwm_event_type_t const type;
};

typedef void (*pwm_event_handler_t) (struct pwm_event_t const* event,
                                     void*                     context);

enum pwm_result_t
{
    pwm_result_success = 0,
    pwm_result_port_out_of_range,
    pwm_result_channel_out_of_range,

    /// Attempt to initialize and already initialized SPIM control block.
    pwm_result_invalid_state,
};

enum pwm_mode_t
{
    pwm_mode_up      = 0u,  ///< The PWM counts up only.
    pwm_mode_up_down = 1u,  ///< The PWM counts up and down.
};

/**
 * Initialize the PWM device driver for use.
 *
 * @param pwm_port          The specific PWM peripheral instance to use.
 * @param pwm_mode
 * @param pwm_counter_max
 * @param pwm_prescaler     Divide the input clock by 2^pwm_prescaler
 * @param pwm_decoder
 *
 * @return enum pwm_result The success or failure code.
 *              The initialization never fails with a result code but will
 *              trap the error with an ASSERT().
 *              @todo remove the result codes if they are never used.
 */
enum pwm_result_t pwm_init(pwm_port_t        pwm_port,
                           enum pwm_mode_t   pwm_mode,
                           uint8_t           pwm_prescaler,
                           uint16_t          pwm_counter_max,
                           gpio_pin_t const* gpio_pins,
                           pwm_channel_t     pwm_channel_count);

/**
 * Stop the PWM module processing and release PWM resources.
 * Must not be called from within an ISR.
 *
 * @param pwm_port The PWM instance.
 */
enum pwm_result_t pwm_deinit(pwm_port_t pwm_port);

enum pwm_result_t pwm_waveform_start(pwm_port_t          pwm_port,
                                     pwm_event_handler_t pwm_event_handler);

/**
 * Stop PWM operation once the sequence in progress completes.
 *
 * @param pwm_port The PWM peripheral which is being aborted.
 */
void pwm_stop(pwm_port_t pwm_port);

#ifdef __cplusplus
}
#endif
