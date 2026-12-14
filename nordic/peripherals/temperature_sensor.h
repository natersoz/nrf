/**
 * @file temperature_sensor.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * A driver for the nRF5x TEMP peripheral, for use without the SoftDevice.
 * While the SoftDevice is enabled it restricts the TEMP peripheral: use
 * sd_temp_get() instead.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * The temperature sensor notification prototype.
 * @param temperature_Cx4 The temperature in 0.25 C units
 * @param context         The user supplied context which was passed in to the
 *                        temperature_sensor_take_measurement() function.
 */
typedef void (* temperature_sensor_event_handler_t)(int32_t temperature_Cx4,
                                                    void*   context);
/**
 * Take a temperature measurement.
 * When the measurement is complete the user supplied event handler
 * will be called. The handler may start the next measurement.
 *
 * @param handler The user supplied temperature event handler.
 * @param context A user supplied context, passed to the handler.
 *
 * @return bool true if the temperature measurement is started successfully.
 *              false if there was a temperature measurement pending; i.e. busy.
 *              false if the handler parameter is null.
 */
bool temperature_sensor_take_measurement(
    temperature_sensor_event_handler_t  handler,
    void*                               context);

#ifdef __cplusplus
}
#endif
