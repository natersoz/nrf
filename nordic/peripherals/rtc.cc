/**
 * @file rtc.cc A Real Time Counter class based on the Nordic RTC peripheral.
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "rtc.h"
#include "project_assert.h"
#include "nrf_cmsis.h"

#include <iterator>

struct rtc_control_block_t
{
    NRF_RTC_Type* const     registers;
    IRQn_Type     const     irq_type;
    rtc_cc_index_t          cc_alloc_count;

    /// The counter overflows, in counts: a multiple of 2^24.
    /// Written only by the RTC interrupt.
    uint64_t volatile       counter_extend;
    rtc_event_handler_t     handler;
    void                    *context;
};

static void irq_handler_rtc(rtc_control_block_t *rtc_control);

#if defined RTC0_ENABLED
static struct rtc_control_block_t rtc_instance_0 =
{
    .registers              = NRF_RTC0,
    .irq_type               = RTC0_IRQn,
    .cc_alloc_count         = 3u,
    .counter_extend         = 0u,
    .handler                = nullptr,
    .context                = nullptr,
};
static struct rtc_control_block_t* const rtc_instance_ptr_0 = &rtc_instance_0;

extern "C" void RTC0_IRQHandler(void)
{
    irq_handler_rtc(&rtc_instance_0);
}
#else
static struct rtc_control_block_t* const rtc_instance_ptr_0 = nullptr;
#endif  // RTC0_ENABLED

#if defined RTC1_ENABLED
static struct rtc_control_block_t rtc_instance_1 =
{
    .registers              = NRF_RTC1,
    .irq_type               = RTC1_IRQn,
    .cc_alloc_count         = 4u,
    .counter_extend         = 0u,
    .handler                = nullptr,
    .context                = nullptr,
};
static struct rtc_control_block_t* const rtc_instance_ptr_1 = &rtc_instance_1;

extern "C" void RTC1_IRQHandler(void)
{
    irq_handler_rtc(&rtc_instance_1);
}
#else
static struct rtc_control_block_t* const rtc_instance_ptr_1 = nullptr;
#endif  // RTC1_ENABLED

#if defined RTC2_ENABLED
static struct rtc_control_block_t rtc_instance_2 =
{
    .registers              = NRF_RTC2,
    .irq_type               = RTC2_IRQn,
    .cc_alloc_count         = 4u,
    .counter_extend         = 0u,
    .handler                = nullptr,
    .context                = nullptr,
};
static struct rtc_control_block_t* const rtc_instance_ptr_2 = &rtc_instance_2;

extern "C" void RTC2_IRQHandler(void)
{
    irq_handler_rtc(&rtc_instance_2);
}
#else
static struct rtc_control_block_t* const rtc_instance_ptr_2 = nullptr;
#endif  // RTC2_ENABLED

struct rtc_control_block_t* const rtc_instances[] =
{
    rtc_instance_ptr_0,
    rtc_instance_ptr_1,
    rtc_instance_ptr_2,
};

/// The low frequency clock which drives the RTC prescaler.
static uint32_t const lfclk_frequency_Hz = 32768;

/// The maximum prescaler divisor allowed. The PRESCALER register is a 12-bit
/// value; the RTC clock frequency is lfclk / (PRESCALER + 1u).
static uint32_t const prescaler_max = (1u << 12u);

/// The RTC counter bit width.
static size_t const rtc_counter_width = 24u;

/// The RTC counter mask.
static uint32_t const rtc_counter_mask = (1u << rtc_counter_width) - 1u;

/// A compare value closer than this to the COUNTER may not trigger an event.
static uint32_t const rtc_cc_counter_min_delta = 2u;

static struct rtc_control_block_t* rtc_control_block(rtc_instance_t rtc_instance)
{
    if (rtc_instance < std::size(rtc_instances))
    {
        return rtc_instances[rtc_instance];
    }
    else
    {
        return nullptr;
    }
}

static void rtc_clear_compare_event(struct rtc_control_block_t* rtc_control,
                                    rtc_cc_index_t              cc_index)
{
    rtc_control->registers->EVENTS_COMPARE[cc_index] = 0u;
    volatile uint32_t dummy = rtc_control->registers->EVENTS_COMPARE[cc_index];
    (void) dummy;
}

static void rtc_clear_overflow_event(struct rtc_control_block_t* rtc_control)
{
    rtc_control->registers->EVENTS_OVRFLW = 0u;
    volatile uint32_t dummy = rtc_control->registers->EVENTS_OVRFLW;
    (void) dummy;
}

void rtc_init(rtc_instance_t        rtc_instance,
              uint32_t              prescaler,
              uint8_t               irq_priority,
              rtc_event_handler_t   handler,
              void                  *context)
{
    struct rtc_control_block_t* const rtc_control = rtc_control_block(rtc_instance);
    ASSERT(rtc_control);
    ASSERT(prescaler <= prescaler_max);
    ASSERT(prescaler >  0u);
    ASSERT(handler);

    uint32_t const prescaler_reg_value  = ((prescaler - 1u) << RTC_PRESCALER_PRESCALER_Pos);

    rtc_control->counter_extend         = 0u;
    rtc_control->handler                = handler;
    rtc_control->context                = context;
    rtc_control->registers->PRESCALER   = prescaler_reg_value;
    rtc_control->registers->TASKS_STOP  = 1u;       // Make certain the RTC is stopped.
    rtc_control->registers->TASKS_CLEAR = 1u;
    rtc_control->registers->INTENCLR    = UINT32_MAX;

    rtc_clear_overflow_event(rtc_control);
    for (rtc_cc_index_t cc_index = 0u; cc_index < rtc_control->cc_alloc_count; ++cc_index)
    {
        rtc_clear_compare_event(rtc_control, cc_index);
        rtc_control->registers->CC[cc_index] = 0u;
    }

    NVIC_SetPriority(rtc_control->irq_type, irq_priority);
    NVIC_ClearPendingIRQ(rtc_control->irq_type);
    NVIC_EnableIRQ(rtc_control->irq_type);

#if 0
    // Debug: Set the RTC counter value to (0 - 16u = 0xFFFFF0) so that
    // The overflow event IRQ occurs soon after start.
    rtc_control->registers->TASKS_TRIGOVRFLW = 1u;
#endif
}

void rtc_deinit(rtc_instance_t rtc_instance)
{
    struct rtc_control_block_t* const rtc_control = rtc_control_block(rtc_instance);
    ASSERT(rtc_control);

    NVIC_ClearPendingIRQ(rtc_control->irq_type);
    NVIC_DisableIRQ(rtc_control->irq_type);
    rtc_control->registers->TASKS_STOP     = 1u;
}

void rtc_start(rtc_instance_t rtc_instance)
{
    struct rtc_control_block_t* const rtc_control = rtc_control_block(rtc_instance);
    ASSERT(rtc_control);

    rtc_control->registers->INTENSET    = 1u << RTC_INTENSET_OVRFLW_Pos;
    rtc_control->registers->TASKS_START = 1u;
}

void rtc_stop(rtc_instance_t rtc_instance)
{
    struct rtc_control_block_t* const rtc_control = rtc_control_block(rtc_instance);
    ASSERT(rtc_control);

    rtc_control->registers->TASKS_STOP = 1u;
}

void rtc_reset(rtc_instance_t rtc_instance)
{
    struct rtc_control_block_t* const rtc_control = rtc_control_block(rtc_instance);
    ASSERT(rtc_control);

    rtc_control->registers->TASKS_CLEAR = 1u;
}

void rtc_cc_set(rtc_instance_t  rtc_instance,
                rtc_cc_index_t  cc_index,
                uint32_t        rtc_ticks)
{
    struct rtc_control_block_t* const rtc_control = rtc_control_block(rtc_instance);
    ASSERT(rtc_control);
    ASSERT(cc_index < rtc_control->cc_alloc_count);

    // A compare value of COUNTER or COUNTER + 1 may not trigger an event:
    // the event would then wait for the 24-bit counter to come round again.
    uint32_t const counter = rtc_control->registers->COUNTER;
    if (((rtc_ticks - counter) & rtc_counter_mask) < rtc_cc_counter_min_delta)
    {
        rtc_ticks = counter + rtc_cc_counter_min_delta;
    }

    rtc_control->registers->CC[cc_index] = rtc_ticks & rtc_counter_mask;
    rtc_control->registers->INTENSET     = (1u << cc_index) << RTC_INTENSET_COMPARE0_Pos;
}

uint32_t rtc_cc_get(rtc_instance_t rtc_instance, rtc_cc_index_t cc_index)
{
    struct rtc_control_block_t* const rtc_control = rtc_control_block(rtc_instance);
    ASSERT(rtc_control);
    ASSERT(cc_index < rtc_control->cc_alloc_count);
    return rtc_control->registers->CC[cc_index];
}

uint32_t volatile* rtc_cc_get_event(rtc_instance_t rtc_instance, rtc_cc_index_t cc_index)
{
    struct rtc_control_block_t* const rtc_control = rtc_control_block(rtc_instance);

    ASSERT(rtc_control);
    ASSERT(cc_index < std::size(rtc_control->registers->EVENTS_COMPARE));

    return &rtc_control->registers->EVENTS_COMPARE[cc_index];
}

uint32_t rtc_cc_get_count(rtc_instance_t rtc_instance, rtc_cc_index_t cc_index)
{
    (void) cc_index;
    struct rtc_control_block_t* const rtc_control = rtc_control_block(rtc_instance);
    ASSERT(rtc_control);

    uint32_t const rtc_count = rtc_control->registers->COUNTER;
    return rtc_count;
}

uint64_t rtc_get_count_ext(rtc_instance_t rtc_instance)
{
    struct rtc_control_block_t* const rtc_control = rtc_control_block(rtc_instance);
    ASSERT(rtc_control);

    // The RTC interrupt may update counter_extend between its two 32-bit
    // reads; read until it is stable. An overflow which the interrupt has not
    // yet handled, being masked or of lower priority than the caller, is
    // pending in EVENTS_OVRFLW: count it if the counter read follows it.
    uint64_t counter_extend;
    uint32_t rtc_count;
    bool     overflow_pending;
    do
    {
        counter_extend   = rtc_control->counter_extend;
        rtc_count        = rtc_control->registers->COUNTER;
        overflow_pending = rtc_control->registers->EVENTS_OVRFLW;
    }
    while (counter_extend != rtc_control->counter_extend);

    if (overflow_pending and (rtc_count < (1u << (rtc_counter_width - 1u))))
    {
        counter_extend += (1u << rtc_counter_width);
    }

    return counter_extend + rtc_count;
}

void rtc_cc_disable(rtc_instance_t  rtc_instance,
                    rtc_cc_index_t  cc_index)
{
    struct rtc_control_block_t* const rtc_control = rtc_control_block(rtc_instance);
    ASSERT(rtc_control);

    rtc_control->registers->INTENCLR = (1u << cc_index) << RTC_INTENCLR_COMPARE0_Pos;
}

uint32_t rtc_ticks_per_second(rtc_instance_t rtc_instance)
{
    return lfclk_frequency_Hz / rtc_prescaler_divisor(rtc_instance);
}

uint32_t rtc_prescaler_divisor(rtc_instance_t rtc_instance)
{
    struct rtc_control_block_t* const rtc_control = rtc_control_block(rtc_instance);
    ASSERT(rtc_control);

    return rtc_control->registers->PRESCALER + 1u;
}

void rtc_enable_interrupt(rtc_instance_t rtc_instance)
{
    struct rtc_control_block_t* const rtc_control = rtc_control_block(rtc_instance);
    ASSERT(rtc_control);

    NVIC_ClearPendingIRQ(rtc_control->irq_type);
    NVIC_EnableIRQ(rtc_control->irq_type);
}

static void irq_handler_rtc(rtc_control_block_t *rtc_control)
{
    // Handle the overflow event first so that observers will get
    // notified with the extended count value.
    if (rtc_control->registers->EVENTS_OVRFLW)
    {
        rtc_control->counter_extend += (1u << rtc_counter_width);
        rtc_clear_overflow_event(rtc_control);
    }

    for (rtc_cc_index_t cc_index = 0u; cc_index < rtc_control->cc_alloc_count; ++cc_index)
    {
        if (rtc_control->registers->EVENTS_COMPARE[cc_index])
        {
            // Clear the event before the handler sets the next compare value,
            // so that an event which follows soon after is not lost.
            rtc_clear_compare_event(rtc_control, cc_index);
            uint32_t const cc_count = rtc_control->registers->CC[cc_index];
            rtc_control->handler(cc_index, cc_count, rtc_control->context);
        }
    }
}

extern "C" void rtc_event_handler(rtc_cc_index_t    cc_index,
                                  uint32_t          cc_count,
                                  void*             context)
{
    rtc *rtc_with_event = static_cast<rtc*>(context);
    rtc_with_event->event_notify(cc_index, cc_count);
}

rtc::rtc(rtc_instance_t rtc_instance, uint8_t  prescaler, uint8_t irq_priority)
    : cc_alloc_count(rtc_control_block(rtc_instance) ?
                     rtc_control_block(rtc_instance)->cc_alloc_count : 0u),
      rtc_instance_(rtc_instance),
      is_running_(false)
{
    rtc_init(rtc_instance, prescaler, irq_priority, rtc_event_handler, this);
}

rtc::~rtc()
{
    rtc_deinit(this->rtc_instance_);
}

void rtc::start()
{
    rtc_start(this->rtc_instance_);
    this->is_running_ = true;
}

void rtc::stop()
{
    rtc_stop(this->rtc_instance_);
    this->is_running_ = false;
}

void rtc::reset()
{
    rtc_reset(this->rtc_instance_);
}

void rtc::cc_set(rtc_cc_index_t cc_index, uint32_t rtc_ticks)
{
    rtc_cc_set(this->rtc_instance_, cc_index, rtc_ticks);
}

uint32_t rtc::cc_get(rtc_cc_index_t cc_index) const
{
    return rtc_cc_get(this->rtc_instance_, cc_index);
}

uint32_t volatile* rtc::cc_get_event(rtc_cc_index_t cc_index)
{
    return rtc_cc_get_event(this->rtc_instance_, cc_index);
}

uint32_t rtc::cc_get_count(rtc_cc_index_t cc_index) const
{
    return rtc_cc_get_count(this->rtc_instance_, cc_index);
}

uint32_t rtc::cc_get_count() const
{
    return rtc_cc_get_count(this->rtc_instance_, 0u);
}

uint32_t rtc::get_count_extend_32() const
{
    return static_cast<uint32_t>(this->get_count_extend_64());
}

uint64_t rtc::get_count_extend_64() const
{
    return rtc_get_count_ext(this->rtc_instance_);
}

void rtc::cc_disable(rtc_cc_index_t cc_index)
{
    rtc_cc_disable(this->rtc_instance_, cc_index);
}

uint32_t rtc::ticks_per_second() const
{
    return rtc_ticks_per_second(this->rtc_instance_);
}

// The conversions use the LFCLK frequency and the prescaler divisor rather
// than ticks_per_second(), which is rounded down.
uint32_t rtc::usec_to_ticks(uint32_t usec) const
{
    uint64_t usec64 = usec;
    usec64 *= lfclk_frequency_Hz;
    usec64 /= uint64_t{1000u} * 1000u * rtc_prescaler_divisor(this->rtc_instance_);
    return static_cast<uint32_t>(usec64);
}

uint32_t rtc::msec_to_ticks(uint32_t msec) const
{
    uint64_t msec64 = msec;
    msec64 *= lfclk_frequency_Hz;
    msec64 /= uint64_t{1000u} * rtc_prescaler_divisor(this->rtc_instance_);
    return static_cast<uint32_t>(msec64);
}

uint64_t rtc::ticks_to_msec(uint64_t ticks) const
{
    ticks *= uint64_t{1000u} * rtc_prescaler_divisor(this->rtc_instance_);
    ticks /= lfclk_frequency_Hz;
    return ticks;
}
