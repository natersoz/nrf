/**
 * @file pwm_test/main.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "pwm.h"
#include "rtc.h"
#include "timer_observer.h"
#include "leds.h"
#include "clocks.h"
#include "gpio_te.h"
#include "nrf_cmsis.h"

#include "logger.h"
#include "rtt_output_stream.h"
#include "segger_rtt.h"
#include "project_assert.h"

#include <array>
#include <iterator>
#include <utility>

// For debug printing of SPI data I/O.
static constexpr bool const print_data = false;

class pwm_test_timer: public timer_observer
{
public:
    using timer_observer::timer_observer;

    pwm_test_timer(expiration_type type, uint32_t expiry_ticks) :
        timer_observer(type, expiry_ticks) {}

    void expiration_notify() override;
};

/// @todo needs implementation
void pwm_test_timer::expiration_notify()
{
}

static timer_observable<> timer_test_observable(1u);
static pwm_test_timer pwm_timer(timer_observer::expiration_type::continuous,
                                timer_test_observable.msec_to_ticks(10u));

static void pwm_event_handler(struct pwm_event_t const* event, void* context)
{
    (void)context;
    led_state_set(2u, false);

    logger &logger = logger::instance();

    switch (event->type)
    {
    case pwm_event_ready:
        logger.debug("PWM [%u] ready:\n");
        break;

    case pwm_waveform_complete:
        logger.debug("PWM [%u] waveform complete:\n");
        break;

    default:
        ASSERT(0);
        break;
    }
}

// RTC: 1024 ticks / second
static rtc  rtc_1(1u, 32u);
static char rtt_os_buffer[4096u];

int main()
{
    lfclk_enable(LFCLK_SOURCE_XO);
    rtc_1.start();
    leds_board_init();

    rtt_output_stream rtt_os(rtt_os_buffer, sizeof(rtt_os_buffer));
    logger& logger = logger::instance();
    logger.set_level(logger::level::info);
    logger.set_output_stream(rtt_os);
    logger.set_rtc(rtc_1);
    segger_rtt_enable();

    logger.info("----- PWM test -----");
    if (logger.get_level() <= logger::level::info)
    {
        logger.info("Only errors will be reported");
    }

    pwm_port_t      const pwm_port          = 0u;
    enum pwm_mode_t const pwm_mode          = pwm_mode_up;
    uint8_t         const pwm_prescaler     = 16u;
    uint32_t        const pwm_counter_max   = (1u << 14u);
    gpio_pin_t      const gpio_pins[4u]     = {6u, 7u, 8u, 11u};
    pwm_channel_t   const pwm_channels      = std::size(gpio_pins);

    enum pwm_result_t pwm_result = pwm_init(pwm_port,
                                            pwm_mode,
                                            pwm_prescaler,
                                            pwm_counter_max,
                                            gpio_pins,
                                            pwm_channels);

    if (pwm_result != pwm_result_success)
    {
        logger.error("pwm_init() failed: %d\n", pwm_result);
    }

    // Don't start the pwm test timer until the PWM is ready.
    timer_test_observable.attach(pwm_timer);

    pwm_waveform_start(pwm_port, pwm_event_handler);

    while (true)
    {
        led_state_set(0u, false);
        __WFE();
        led_state_set(0u, true);

        logger.flush();
    }
}
