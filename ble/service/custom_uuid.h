/**
 * @file ble/service/custom_uuid.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * The 128-bit UUIDs of the custom services and characteristics.
 *
 * The custom base UUID is 0000CCCC-SSSS-494C-86C6-052628E7D83F:
 * - SSSS, bytes [4:5] big-endian, is the 16-bit custom service value.
 * - CCCC, bytes [2:3] big-endian, is the 16-bit custom characteristic value;
 *   0x0000 for the service UUID itself.
 *
 * Bytes [2:3] are the bytes which the Nordic softdevice replaces with a
 * 16-bit value for a vendor specific UUID; little-endian bytes [12:13].
 * So the characteristics of a service share one 128-bit base, and each
 * service uses one entry of the softdevice vendor specific UUID table;
 * see nordic::ble_stack::set_gatt_custom_uuid_count().
 *
 * The central and the peripheral must build identical UUIDs; do not change
 * the base or the values of the enumerations below.
 */

#pragma once

#include "ble/uuid.h"

namespace ble
{
namespace service
{
namespace custom
{

enum class services: uint16_t
{
    adc_sensor      = 0x0001,
};

enum class characteristics: uint16_t
{
    adc_samples     = 0x0001,
    adc_enable      = 0x0002,
    adc_scaling     = 0x0003,   ///< Reserved; not yet implemented.
};

/**
 * Create a uuid with a custom service value.
 *
 * @param service           The 16-bit custom ID for the service.
 * @return ble::att::uuid   The uuid set with the custom service value.
 */
ble::att::uuid uuid_service(services service);

/**
 * Create a uuid with a custom characteristic value.
 *
 * @param service           The 16-bit custom ID of the service which
 *                          contains the characteristic.
 * @param characteristic    The 16-bit custom ID for the characteristic.
 * @return ble::att::uuid   The uuid set with the custom characteristic value.
 */
ble::att::uuid uuid_characteristic(services        service,
                                   characteristics characteristic);

} // namespace custom
} // namespace service
} // namespace ble
