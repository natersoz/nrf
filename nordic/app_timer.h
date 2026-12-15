/**
 * @file app_timer.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * An implementation of the Nordic SDK app_timer interface. Each app_timer is
 * an rtc_observer attached to the rtc_observable passed to app_timer_init();
 * timer expirations are notified from that RTC's interrupt.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus

#include "rtc.h"
#include "rtc_observer.h"

/**
 * Initialize the app_timer module by passing in an RTC observable instance.
 * The app_timer will use the rtc_observable to perform app_timer operations
 * with each app_timer implemented as an rtc_observer attached to this
 * rtc_observable.
 *
 * @note The app_timer can only be initialized from this C++ call.
 */
void app_timer_init(rtc_observable<>& rtc);

extern "C" {
#endif

/// Minimum value of the timeout_ticks parameter of app_timer_start().
#define APP_TIMER_MIN_TIMEOUT_TICKS     5

/// Application time-out handler type.
typedef void (* app_timer_timeout_handler_t)(void *context);

typedef enum
{
    APP_TIMER_MODE_SINGLE_SHOT,     /// The timer will expire only once.
    APP_TIMER_MODE_REPEATED         /// The timer will restart each time it expires.
} app_timer_mode_t;

/// The size of the memory reserved for each timer; at least the size of the
/// rtc_observer implementing it (checked in app_timer.cc).
#define APP_TIMER_NODE_SIZE     ((size_t) 64u)
struct app_timer_t
{
    uint32_t data[APP_TIMER_NODE_SIZE / sizeof(uint32_t)];
};

typedef struct app_timer_t app_timer_t;

/**
 * Timer ID type.
 * Never declare a variable of this type, but use the macro @ref APP_TIMER_DEF instead.
 */
typedef struct app_timer_t* app_timer_id_t;

/**
 * @brief Create a timer identifier and statically allocate memory for the timer.
 *
 * @param timer_id Name of the timer identifier variable that will be used to control the timer.
 */
#define APP_TIMER_CONCAT_2(x, y)    x##y
#define APP_TIMER_DEF(timer_id)                                         \
    static app_timer_t APP_TIMER_CONCAT_2(timer_id,_data) = { {0} };    \
    static const app_timer_id_t timer_id = &APP_TIMER_CONCAT_2(timer_id,_data)

/**
 * Convert the time interval in milliseconds to the same timer interval
 * in app_timer ticks.
 *
 * @param time_in_msec The number of milliseconds of interest.
 *
 * @return uint32_t The equivalent number of ticks.
 */
uint32_t APP_TIMER_TICKS(uint32_t time_in_msec);

/**
 * Create an app_timer instance. The app_timer_id_t must have been
 * instantiated with the APP_TIMER_DEF() macro.
 *
 * @param p_timer_id The app timer instance to use as the memory for
 *                   timer creation.
 * @param mode       @see app_timer_mode_t
 * @param timeout_handler The timer expiration completion handler.
 *
 * @return uint32_t Always NRF_SUCCESS (can be ignored).
 * @note A timer must be stopped before it is created again.
 */
uint32_t app_timer_create(app_timer_id_t const        *p_timer_id,
                          app_timer_mode_t            mode,
                          app_timer_timeout_handler_t timeout_handler);

/**
 * Start a timer, or restart a running one with a new timeout.
 *
 * @param timer_id      The timer created with app_timer_create().
 * @param timeout_ticks The timeout; at least APP_TIMER_MIN_TIMEOUT_TICKS.
 * @param context       Passed to the timeout handler.
 *
 * @return uint32_t NRF_SUCCESS, or NRF_ERROR_INVALID_PARAM if timeout_ticks
 *                  is less than APP_TIMER_MIN_TIMEOUT_TICKS.
 */
uint32_t app_timer_start(app_timer_id_t   timer_id,
                         uint32_t         timeout_ticks,
                         void             *context);

/// Stop a timer. @return uint32_t Always NRF_SUCCESS.
uint32_t app_timer_stop(app_timer_id_t timer_id);

/// Stop all timers created with app_timer_create(). @return Always NRF_SUCCESS.
uint32_t app_timer_stop_all(void);

/**
 * @{
 * Pause and resume all timers by stopping and starting the RTC.
 * @note The RTC is shared with its other observers, such as the logger
 *       timestamps; they are paused as well.
 */
void app_timer_pause(void);
void app_timer_resume(void);
/** @} */

/** @return uint32_t The difference between 2 application timer counts. */
static inline uint32_t app_timer_cnt_diff_compute(uint32_t   ticks_to,
                                                  uint32_t   ticks_from)
{
    return ticks_to - ticks_from;
}

/**
 * @return uint32_t The running RTC value read from the app_timer RTC1.
 * This is a 32-bit value that wraps around.
 */
uint32_t app_timer_cnt_get(void);

#ifdef __cplusplus
}
#endif

