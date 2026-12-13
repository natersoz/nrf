/**
 * @file ble/service/adc_sensor_service.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/gatt_service.h"
#include "ble/gatt_descriptors.h"
#include "ble/gatts_value_notify.h"
#include "ble/service/custom_uuid.h"
#include "logger.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <system_error>

namespace ble
{
namespace service
{
namespace custom
{

template<typename sample_type, size_t channel_count>
struct adc_samples_characteristic;

template<typename sample_type>
class adc_sensor_acquisition
{
public:
    virtual ~adc_sensor_acquisition()                                = default;

    adc_sensor_acquisition()                                         = default;
    adc_sensor_acquisition(adc_sensor_acquisition const&)            = delete;
    adc_sensor_acquisition(adc_sensor_acquisition &&)                = delete;
    adc_sensor_acquisition& operator=(adc_sensor_acquisition const&) = delete;
    adc_sensor_acquisition& operator=(adc_sensor_acquisition&&)      = delete;

    virtual void init() = 0;
    virtual void conversion_start() = 0;
    virtual void conversion_stop() = 0;
};

/**
 * @class adc_samples_cccd
 * The CCCD of the ADC samples characteristic: enabling notifications or
 * indications starts the ADC conversions, disabling both stops them.
 * A disconnection clears the CCCD with write(), which stops them.
 */
template<typename sample_type, size_t channel_count>
class adc_samples_cccd: public gatt::cccd
{
public:
    adc_samples_cccd(adc_samples_characteristic<sample_type, channel_count>& chr):
        gatt::cccd(chr),
        characteristic_(chr)
    {
    }

    virtual ble::att::length_t write(ble::att::op_code    write_type,
                                     ble::att::length_t   offset,
                                     ble::att::length_t   length,
                                     void const*          data) override
    {
        bool const notif_prev   = this->notifications_enabled();
        bool const indic_prev   = this->indications_enabled();
        bool const enabled_prev = notif_prev or indic_prev;

        ble::att::length_t const n_write =
            gatt::cccd::write(write_type, offset, length, data);

        bool const notif_curr   = this->notifications_enabled();
        bool const indic_curr   = this->indications_enabled();
        bool const enabled_curr = notif_curr or indic_curr;

        if (this->characteristic_.adc_sensor_acq())
        {
            if (enabled_prev and not enabled_curr)
            {
                this->characteristic_.adc_sensor_acq()->conversion_stop();
            }
            else if (not enabled_prev and enabled_curr)
            {
                this->characteristic_.adc_sensor_acq()->conversion_start();
            }
            else
            {
                // Enable status unchanged.
            }
        }

        return n_write;
    }

private:
    adc_samples_characteristic<sample_type, channel_count>& characteristic_;
};

/**
 * @class adc_samples_characteristic
 * A custom characteristic for emitting ADC sample data: one sample_type
 * value per converted channel.
 *
 * @note
 * gatts::value_notify() is relied on to write the samples to the value data_:
 * the Nordic SoftDevice does so when it sends a notification or indication,
 * since the value is stored in user memory. This may be an issue for other
 * stack implementations.
 *
 * @tparam sample_type   The data type into which ADC samples are converted.
 *                       These could be: uint8_t, int8_t, uint16_t, int16_t,
 *                       uint32_t, int32_t.
 * @tparam channel_count The number of ADC channels which may be simultaneously
 *                       converted.
 */
template<typename sample_type, size_t channel_count>
struct adc_samples_characteristic: public gatt::characteristic
{
public:
    using value_type = sample_type;

    virtual ~adc_samples_characteristic() override                            = default;

    adc_samples_characteristic(adc_samples_characteristic const&)             = delete;
    adc_samples_characteristic(adc_samples_characteristic &&)                 = delete;
    adc_samples_characteristic& operator=(adc_samples_characteristic const&)  = delete;
    adc_samples_characteristic& operator=(adc_samples_characteristic&&)       = delete;

    adc_samples_characteristic() :
        gatt::characteristic(
            uuid_characteristic(custom::services::adc_sensor,
                                custom::characteristics::adc_samples),
            gatt::properties::read   |
            gatt::properties::notify |
            gatt::properties::indicate),
        cccd(*this),
        adc_sensor_acq_(nullptr),
        data_{},
        data_length_(0u)
    {
        this->descriptor_add(cccd);
    }

    virtual void const* data_pointer() const override {
        return this->data_.data();
    }

    /**
     * The value holds the samples of the most recent conversion: one sample
     * per converted channel. It is empty until the first conversion.
     * A notification sends only the converted channels.
     */
    virtual att::length_t data_length() const override {
        return this->data_length_;
    }

    /// The value has room for samples from every channel.
    virtual att::length_t data_length_max() const override {
        return this->data_.size() * sizeof(sample_type);
    }

    /// The value length follows the number of channels converted.
    virtual bool data_length_is_variable() const override { return true; }

    /**
     * Associate an implementation of the adc_sensor_acquisition class with this
     * characteristic. This is not applied within the ctor due to mutual
     * co-dependencies: adc_samples_characteristic and the adc_sensor_acquisition
     * implementation. So the association is made once both are constructed.
     *
     * @param adc_sensor_acq The adc_sensor_acquisition implementation class.
     * This class ties the ADC sampling operation together with this BLE
     * characteristic and its cccd.
     */
    void set_adc_sensor_acq(adc_sensor_acquisition<sample_type> &adc_sensor_acq)
    {
        this->adc_sensor_acq_ = &adc_sensor_acq;
    }

    adc_sensor_acquisition<sample_type> *adc_sensor_acq() {
        return this->adc_sensor_acq_;
    }

    adc_sensor_acquisition<sample_type> const* adc_sensor_acq() const {
        return this->adc_sensor_acq_;
    }

    void sample_conversion_complete(sample_type const*  adc_samples,
                                    uint16_t            adc_samples_length)
    {
        att::length_t const length = static_cast<att::length_t>(
            std::min<std::size_t>(adc_samples_length, channel_count) *
            sizeof(sample_type));

        std::errc const error = ble::gatts::value_notify(
            *this, this->cccd, adc_samples, length);

        if ((error == std::errc{}) or ble::gatts::is_send_pending(error))
        {
            // The stack wrote the samples to the value, whether or not they
            // were sent.
            this->data_length_ = length;
        }

        if (ble::gatts::is_send_pending(error))
        {
            // The prior samples have yet to be sent, or confirmed.
            // Drop these samples; the next will be more recent.
            logger::instance().warn("ADC samples dropped");
        }

        /// @todo When the notification data format is complete the RTC would
        /// provide a decent timestamp. It can be read asynchronously.
        /// (The TIMER cannot be read asynchronously).
        /// uint32_t const ticks = rtc_1.get_count_extend_32();
        /// uint32_t const conversion_usec = (conversion_ticks * 1000000u) / rtc_1.ticks_per_second();
    }

    adc_samples_cccd<sample_type, channel_count> cccd;

private:
    adc_sensor_acquisition<sample_type>*    adc_sensor_acq_;
    std::array<sample_type, channel_count>  data_;
    att::length_t                           data_length_;
};

/**
 * @class adc_enable_characteristic
 * A custom characteristic for enabling/disabling ADC sample data: one byte
 * per channel, 0 disabled and non-zero enabled. A client may write any byte
 * value, so the value is stored as uint8_t, not bool.
 *
 * @note The value is not used yet: every channel is converted whatever its
 * enable byte.
 *
 * @tparam channel_count The maximum number of channels of the ADC can acquire.
 * This value should match the value used in adc_samples_characteristic.
 */
template<size_t channel_count>
struct adc_enable_characteristic: public gatt::characteristic
{
public:
    virtual ~adc_enable_characteristic() override                           = default;

    adc_enable_characteristic(adc_enable_characteristic const&)             = delete;
    adc_enable_characteristic(adc_enable_characteristic &&)                 = delete;
    adc_enable_characteristic& operator=(adc_enable_characteristic const&)  = delete;
    adc_enable_characteristic& operator=(adc_enable_characteristic&&)       = delete;

    adc_enable_characteristic():
        gatt::characteristic(uuid_characteristic(custom::services::adc_sensor,
                                                 custom::characteristics::adc_enable),
            gatt::properties::read_write),
        sample_enable{}
    {
    }

    virtual void const* data_pointer() const override {
        return this->sample_enable.data();
    }

    virtual att::length_t data_length() const override {
        return static_cast<att::length_t>(this->sample_enable.size());
    }

    /// @return true if the channel is enabled; false if not, or out of range.
    bool channel_enabled(std::size_t channel) const {
        return (channel < channel_count) and (this->sample_enable[channel] != 0u);
    }

    std::array<uint8_t, channel_count> sample_enable;
};

class adc_sensor_service: public gatt::service
{
public:
    virtual ~adc_sensor_service() override                      = default;

    adc_sensor_service(adc_sensor_service const&)               = delete;
    adc_sensor_service(adc_sensor_service &&)                   = delete;
    adc_sensor_service& operator=(adc_sensor_service const&)    = delete;
    adc_sensor_service& operator=(adc_sensor_service&&)         = delete;

    /** Construct an ADC Sensor Service as a primary service. */
    adc_sensor_service():
        gatt::service(uuid_service(custom::services::adc_sensor),
                      gatt::attribute_type::primary_service)
    {
    }

    /**
     * Construct an ADC Sensor Service as a primary or secondary service.
     *
     * @param attr_type Specify whether the ADC Sensor Service is a
     * primary or secondary service.
     */
    adc_sensor_service(gatt::attribute_type attr_type):
        service(custom::uuid_service(custom::services::adc_sensor), attr_type)
    {
    }
};

} // namespace custom
} // namespace service
} // namespace ble

