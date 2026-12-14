/**
 * @file ble_peripheral/nordic_saadc_sensor_acquisition.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "nordic_saadc_sensor_acquisition.h"
#include "ble/service/adc_sensor_service.h"
#include "nordic/peripherals/saadc.h"

#include "timer.h"
#include "timer_observer.h"

#include "logger.h"
#include "project_assert.h"

#include <nrf_peripherals.h>
#include <nrf_soc.h>

#include <cstdlib>

static_assert(nordic::saadc_input_channel_count == SAADC_CH_NUM,
              "The SAADC channel count must match the device.");

namespace nordic
{

void saadc_sensor_acquisition::init()
{
    // The STARTED event queues the next buffer, which must be in place before
    // the next sample; at one sample a second the priority is not critical.
    uint8_t const irq_priority = 5u;
    ::saadc_init(saadc_conversion_resolution_12_bit,
                 saadc_event_handler,
                 this,
                 irq_priority);

    this->calibrate();

    ::saadc_input_configure_single_ended(0u,
                                         saadc_input_AIN0,
                                         saadc_input_termination_none,
                                         saadc_gain_div_6,
                                         saadc_reference_600mV,
                                         saadc_tacq_40_usec);

    ::saadc_input_configure_single_ended(1u,
                                         saadc_input_AIN1,
                                         saadc_input_termination_none,
                                         saadc_gain_div_6,
                                         saadc_reference_600mV,
                                         saadc_tacq_40_usec);

    // Attach exclusively so that the events triggered by the timer comparator
    // (CC) register are only used by the saadc_sensor_acquisition class.
    // This reserves the cc_index exclusively for our use until
    // detach_exclusive() is called. We can still call detach() and keep the
    // channel exclusively owned.
    timer_observable<>::cc_index_t const cc_index =
        this->timer_observable_.attach_exclusive(this->saadc_sample_timer_);

    // Fail hard if we could not reserved a timer index.
    ASSERT(cc_index != timer_observable<>::cc_index_unassigned);

    // Initially detach so that timer interrupts are disabled.
    // The channel index is still reserved for us.
    this->timer_observable_.detach(this->saadc_sample_timer_);

    this->saadc_trigger_event_ = this->timer_observable_.cc_get_event(cc_index);
}

void saadc_sensor_acquisition::conversion_start()
{
    logger& logger = logger::instance();

    // The saadc_sample_timer_ is not expected to be attached, but check it.
    if (not this->saadc_sample_timer_.is_attached())
    {
        this->timer_observable_.attach(this->saadc_sample_timer_);
    }
    else
    {
        logger.warn("conversion_start: saadc_sample_timer_ already attached");
    }

    this->calibrate_on_temperature_change();

    sample_buffer& buffer = this->next_sample_buffer();
    logger.debug("conversion_start: buffer: 0x%p, index: %u",
                 buffer.data(), this->sample_buffer_bank_index);

    ::saadc_conversion_start(buffer.data(),
                             buffer.size(),
                             this->saadc_trigger_event_);
}

void saadc_sensor_acquisition::conversion_stop()
{
    if (this->saadc_sample_timer_.is_attached())
    {
        this->timer_observable_.detach(this->saadc_sample_timer_);
    }
    else
    {
        logger::instance().warn("conversion_stop: saadc_sample_timer_ not attached");
    }

    ::saadc_conversion_stop();
}

void saadc_sensor_acquisition::saadc_conversion_started()
{
    // Queue the next buffer for SAADC conversions.
    sample_buffer& buffer = this->next_sample_buffer();
    ::saadc_queue_conversion_buffer(buffer.data(), buffer.size());
}

void saadc_sensor_acquisition::saadc_conversion_complete(int16_t const* sample_data,
                                                         uint16_t       sample_count)
{
    this->adc_samples_characteristic_.sample_conversion_complete(sample_data, sample_count);

    // The SAADC is idle until the next timer trigger: calibrate now if needed.
    this->conversion_count_ += 1u;
    if (this->conversion_count_ >= temperature_check_interval)
    {
        this->conversion_count_ = 0u;
        this->calibrate_on_temperature_change();
    }
}

void saadc_sensor_acquisition::calibrate()
{
    int32_t temperature = 0;
    [[maybe_unused]] uint32_t const error = sd_temp_get(&temperature);
    ASSERT(error == NRF_SUCCESS);

    this->calibrated_ = ::saadc_calibrate();
    this->calibration_temperature_ = temperature;

    // The temperature is in units of 0.25 degrees C.
    uint32_t const temperature_abs = static_cast<uint32_t>(std::abs(temperature));
    logger::instance().info("SAADC calibration: %s, temperature: %s%u.%02u C",
                            this->calibrated_ ? "done" : "failed",
                            (temperature < 0) ? "-" : "",
                            temperature_abs / 4u, (temperature_abs % 4u) * 25u);
}

void saadc_sensor_acquisition::calibrate_on_temperature_change()
{
    int32_t temperature = 0;
    [[maybe_unused]] uint32_t const error = sd_temp_get(&temperature);
    ASSERT(error == NRF_SUCCESS);

    // A failed calibration is retried at the next check.
    if ((not this->calibrated_) or
        (std::abs(temperature - this->calibration_temperature_) >= calibration_temperature_delta))
    {
        this->calibrate();
    }
}

size_t saadc_sensor_acquisition::sample_bank_increment(size_t index) const
{
    index += 1u;
    return (index >= sample_buffer_depth) ? 0u : index;
}

saadc_sensor_acquisition::sample_buffer& saadc_sensor_acquisition::next_sample_buffer()
{
    this->sample_buffer_bank_index = this->sample_bank_increment(this->sample_buffer_bank_index);
    return sample_buffer_banks[this->sample_buffer_bank_index];
}

void saadc_sensor_acquisition::saadc_event_handler(
    saadc_event_type_t              event_type,
    union saadc_event_info_t const* event_info,
    void*                           context)
{
    logger &logger = logger::instance();

    saadc_sensor_acquisition* saadc_sensor_acq =
        static_cast<saadc_sensor_acquisition *>(context);
    ASSERT(saadc_sensor_acq);

    switch (event_type)
    {
    case saadc_event_conversion_started:
        saadc_sensor_acq->saadc_conversion_started();
        break;
    case saadc_event_conversion_stop:
        logger.debug("SAADC event: conversion stop: 0x%p, %d samples",
                     event_info->conversion.data, event_info->conversion.length);
        break;
    case saadc_event_conversion_complete:
        saadc_sensor_acq->saadc_conversion_complete(
            event_info->conversion.data, event_info->conversion.length);
        break;
    case saadc_event_limit_lower:
        {
            struct saadc_limits_t const limits =
                saadc_get_channel_limits(event_info->limits_exceeded.input_channel);
            logger.info("SAADC event: chan: %d, lower limit %u 0x%x exceeded",
                        event_info->limits_exceeded.input_channel, limits.lower, limits.lower);
        }
        break;
    case saadc_event_limit_upper:
        {
            struct saadc_limits_t const limits =
                saadc_get_channel_limits(event_info->limits_exceeded.input_channel);
            logger.info("SAADC event: chan: %d, upper limit %u 0x%x exceeded",
                        event_info->limits_exceeded.input_channel, limits.upper, limits.upper);
        }
        break;
    case saadc_event_calibration_complete:
        logger.info("SAADC event: calibration complete");
        break;
    default:
        ASSERT(0);
        break;
    }
}

void saadc_sample_timer::expiration_notify()
{
    // The timer compare event triggers the SAADC through PPI; nothing to do.
}

} // namespace nordic
