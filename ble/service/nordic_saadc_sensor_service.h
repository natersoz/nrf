/**
 * @file ble/service/nordic_saadc_sensor_service.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * The custom ADC sensor service fixed to the nRF52 SAADC: int16_t samples
 * from up to 8 input channels.
 */

#pragma once

#include "ble/service/adc_sensor_service.h"
#include <cstdint>

namespace nordic
{

/// The number of SAADC input channels; checked against SAADC_CH_NUM in
/// ble_peripheral/nordic_saadc_sensor_acquisition.cc.
inline constexpr uint8_t const saadc_input_channel_count  = 8u;

using adc_sensor_acquisition =
    ble::service::custom::adc_sensor_acquisition<int16_t>;
using saadc_samples_characteristic =
    ble::service::custom::adc_samples_characteristic<int16_t, saadc_input_channel_count>;
using saadc_enable_characteristic =
    ble::service::custom::adc_enable_characteristic<saadc_input_channel_count>;

using saadc_sensor_service = ble::service::custom::adc_sensor_service;

} // namespace nordic

