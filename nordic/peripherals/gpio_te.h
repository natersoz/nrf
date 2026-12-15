/**
 * @file gpio_te.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "gpio_pin.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/// A type for enumerating, identifying Nordic GPIO Task/Event (TE) channels.
typedef uint8_t gpio_te_channel_t;

/**
 * The GPIO TE interrupt handler function signature.
 *
 * @param gpio_te_channel The GPIO TE channel which triggered the interrupt.
 * @param The user supplied context associated with GPIO TE events.
 */
typedef void (* gpio_te_pin_event_handler_t) (gpio_te_channel_t gpio_te_channel,
                                              void*             context);

/**
 * The GPIO TE PORT event handler function signature.
 *
 * Each GPIO pin configured with a SENSE level reports when its input matches
 * that level. The driver then switches the pin's SENSE to the opposite level,
 * so that the pin's DETECT signal goes low and the pin reports again when its
 * input changes back. Each pin therefore reports both of its transitions,
 * for a button both the press and the release.
 *
 * @param pins      The pins whose input matched their SENSE level,
 *                  one bit per pin number.
 * @param pins_high Of those pins, the ones whose input was sensed high.
 *                  The others in pins were sensed low.
 * @param context   The user supplied context passed to gpio_te_port_enable().
 */
typedef void (* gpio_te_port_event_handler_t) (uint32_t pins,
                                               uint32_t pins_high,
                                               void*    context);

/**
 * @enum gpio_te_polarity_t
 * Select the polarity for both GPIO TE tasks and events.
 * For tasks, this determines what output the pins will have when an event
 * occurs. rising: high level, falling: low level, toggle: change the level.
 * For events, this determines what triggers the event.
 * In this case toggle means that any change on the pin triggers the event.
 */
enum gpio_te_polarity_t
{
    gpio_te_polarity_none       = 0u,
    gpio_te_polarity_rising     = 1u,
    gpio_te_polarity_falling    = 2u,
    gpio_te_polarity_toggle     = 3u,
    gpio_te_polarity_limit      = 4u        ///< Used for range error checking.
};

/**
 * @enum gpio_te_output_init_t
 * For tasks, set the initial output value.
 */
enum gpio_te_output_init_t
{
    gpio_te_output_init_low     = 0u,
    gpio_te_output_init_high    = 1u,
    gpio_te_output_init_limit   = 2u        ///< Used for range error checking.
};

enum { gpio_te_channel_invalid = (gpio_te_channel_t)(-1) };

/**
 * Initialize the GPIO TE module.
 * @note Interrupt processing is optional and only relevant for GPIO TE events,
 * not tasks. If interrupts are to be ignored then parameters
 * event_handler and context should be set to null.
 * Setting the event_handler to null will disable GPIO TE pin related events.
 * @note Calling this function disables the port events.
 * To enable port events call gpio_te_port_enable().
 * Port events are handled independently of pin events.
 * @note If the module is already initialized, for instance by a driver that
 * allocated a channel, only the interrupt priority is set; allocated channels
 * and the port event are kept.
 *
 * @param irq_priority The interrupt priority for handling GPIO events.
 */
void gpio_te_init(uint8_t irq_priority);

/**
 * Determine whether the GPIO TE module has been initialized.
 * @return bool true if it has been initialized; false if not.
 */
bool gpio_te_is_initialized(void);

/**
 * Enable the Port event.
 * @see nRF52832 Product Specification v1.4, 21.2 GPIOTE Port event
 *
 * Once GPIO pins have been configured as the source for DETECT, this function
 * can be called to enable the Port event.
 * Pins that already match their SENSE level are reported straight away.
 *
 * @param port_event_handler When the Port event occurs this function will be called.
 * @param port_event_context When the Port event occurs the port event handler
 *                           will be passed context as its parameter.
 * @param latched_detection  true:  DETECT follows the LATCH register
 *                                  (DETECTMODE LDETECT), so a pin that changes
 *                                  for a short time is still reported.
 *                           false: DETECT follows the pin inputs directly.
 *                           Either way the pins are reported from LATCH.
 */
void gpio_te_port_enable(gpio_te_port_event_handler_t   port_event_handler,
                         void*                          port_event_context,
                         bool                           latched_detection);

/**
 * Disable the Port event.
 * @see nRF52832 Product Specification v1.4, 21.2 GPIOTE Port event
 * This function should be called prior to configuring GPIO pins as the source
 * for DETECT.
 */
void gpio_te_port_disable(void);

/**
 * Determine whether the GPIO TE channel is allocated or not.
 * @note This value is boolean opposite of calling gpio_te_channel_is_free().
 *
 * @param channel The GPIO TE channel.
 * @return bool true if allocated, false if free.
 */
bool gpio_te_channel_is_allocated(gpio_te_channel_t channel);

/**
 * Determine whether the GPIO TE channel is free or not; opposite of allocated.
 * @param channel The GPIO TE channel.
 * @return bool true if free, false if allocated.
 */
bool gpio_te_channel_is_free(gpio_te_channel_t channel);

/**
 * Determine if the GPIO TE channel is allocated as an event.
 *
 * @param channel The GPIO TE channel.
 * @return bool true if allocated as an event; false if free or
 *                   the channel is allocated as a task.
 */
bool gpio_te_channel_is_allocated_as_event(gpio_te_channel_t channel);

/**
 * Determine if the GPIO TE channel is allocated as a task.
 *
 * @param channel The GPIO TE channel.
 * @return bool true if allocated as a task; false if free or
 *                   the channel is allocated as an event.
 */
bool gpio_te_channel_is_allocated_as_task(gpio_te_channel_t channel);

/**
 * Allocate a GPIO TE channel for handling tasks;
 * that is, providing a GPIO output level when the task is triggered,
 * for instance by an event connected to it through PPI.
 * The channel is configured as a task straight away.
 *
 * @param pin_no         The GPIO pin driven by the channel.
 * @param polarity       What TASKS_OUT does to the pin: set, clear or toggle.
 * @param initial_output The pin level when the channel is configured.
 *
 * @return gpio_te_channel_t The GPIO TE channel allocated for use.
 * @retval gpio_te_channel_invalid If no channel was free for allocation.
 */
gpio_te_channel_t gpio_te_allocate_channel_task(
    gpio_pin_t                 pin_no,
    enum gpio_te_polarity_t    polarity,
    enum gpio_te_output_init_t initial_output);

/**
 * Allocate a GPIO TE channel for handling events.
 * The channel is configured as an event straight away.
 * - When there is a pin_event_handler, gpio_te_channel_enable_event()
 *   enables the channel interrupt and the handler is called on each event.
 * - The event can trigger a task through PPI;
 *   see gpio_te_channel_get_event_in().
 *
 * @param pin_no            The GPIO pin sensed by the channel.
 * @param polarity          The pin transition that generates the event.
 * @param pin_event_handler Called on each event; may be null.
 * @param pin_context       Passed to pin_event_handler; null if there is
 *                          no handler.
 *
 * @return gpio_te_channel_t The GPIO TE channel allocated for use.
 * @retval gpio_te_channel_invalid If no channel was free for allocation.
 */
gpio_te_channel_t gpio_te_allocate_channel_event(
    gpio_pin_t                  pin_no,
    enum gpio_te_polarity_t     polarity,
    gpio_te_pin_event_handler_t pin_event_handler,
    void*                       pin_context);

/**
 * Release a GPIO TE channel from use.
 * @param channel The GPIO TE channel.
 */
void gpio_te_channel_release(gpio_te_channel_t channel);

/**
 * Determine the GPIO pin assigned to a specific GPIO TE channel.
 *
 * @param channel The GPIO TE channel.
 * @return gpio_pin_t The pin assigned to the GPIO TE channel.
 * @retval (gpio_pin_t)(-1) If the channel is not allocated.
 */
gpio_pin_t gpio_te_channel_get_pin(gpio_te_channel_t channel);

/**
 * Enable the GPIO TE task. ASSERTs that a channel is allocated as a task.
 * @param channel The GPIO TE channel.
 */
void gpio_te_channel_enable_task(gpio_te_channel_t channel);

/**
 * Enable the GPIO TE event. ASSERTs that a channel is allocated as an event.
 * @param channel The GPIO TE channel.
 */
void gpio_te_channel_enable_event(gpio_te_channel_t channel);

/**
 * Disable the channel. The channel may be either a task or event.
 * The channel stays allocated; enable it again with
 * gpio_te_channel_enable_task() or gpio_te_channel_enable_event().
 * @param channel The GPIO TE channel.
 */
void gpio_te_channel_disable(gpio_te_channel_t channel);

/**
 * @{
 * Get the task to a channel.
 * The channel must have already been allocated and no checking is performed.
 *
 * @param channel The GPIO TE channel.
 * @return uint32_t volatile* The task register pointer.
 */
uint32_t volatile* gpio_te_channel_get_task_out(gpio_te_channel_t channel);
uint32_t volatile* gpio_te_channel_get_task_clr(gpio_te_channel_t channel);
uint32_t volatile* gpio_te_channel_get_task_set(gpio_te_channel_t channel);
/** @} */

/**
 * Get the event register of a channel, for connecting it to a task with PPI.
 *
 * @param channel The GPIO TE channel.
 * @return uint32_t volatile* The EVENTS_IN register pointer.
 */
uint32_t volatile* gpio_te_channel_get_event_in(gpio_te_channel_t channel);

#ifdef __cplusplus
}   // extern "C"
#endif
