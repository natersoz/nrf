/**
 * @file ble/service/custom_uuid.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "custom_uuid.h"

namespace ble
{
namespace service
{
namespace custom
{

/**
 * The Bluetooth LE Custom Base UUID
 * 0000CCCC-SSSS-494C-86C6-052628E7D83F
 *
 * @note The 16-bit service value is set in bytes [4:5], big-endian.
 * @note The 16-bit characteristic value is set in bytes [2:3], big-endian.
 *       These are the bytes which the Nordic softdevice replaces with a 16-bit
 *       value for a vendor specific UUID; little-endian bytes [12:13].
 *       So the characteristics of a service share one 128-bit base, and each
 *       service uses one entry of the softdevice vendor specific UUID table;
 *       see nordic::ble_stack::set_gatt_custom_uuid_count().
 */
constexpr boost::uuids::uuid const uuid_base
{{
    0x00, 0x00,
    0x00, 0x00,     // The characteristic value.
    0x00, 0x00,     // The service value.
    0x49, 0x4C,     // Fixed.
    0x86, 0xC6,
    0x05, 0x26, 0x28, 0xE7, 0xD8, 0x3F
}};

static void uuid_set_service(ble::att::uuid& uuid, services service)
{
    uint16_t const service_u16 = static_cast<uint16_t>(service);
    uint8_t *uuid_ptr = uuid.begin() + 4u;
    *uuid_ptr++ = static_cast<uint8_t>(service_u16 >>  8u);
    *uuid_ptr++ = static_cast<uint8_t>(service_u16 >>  0u);
}

static void uuid_set_characteristic(ble::att::uuid& uuid,
                                    characteristics characteristic)
{
    uint16_t const characteristic_u16 = static_cast<uint16_t>(characteristic);
    uint8_t *uuid_ptr = uuid.begin() + 2u;
    *uuid_ptr++ = static_cast<uint8_t>(characteristic_u16 >>  8u);
    *uuid_ptr++ = static_cast<uint8_t>(characteristic_u16 >>  0u);
}

ble::att::uuid& uuid_service(ble::att::uuid& uuid, services service)
{
    uuid = uuid_base;
    uuid_set_service(uuid, service);
    return uuid;
}

ble::att::uuid uuid_service(services service)
{
    ble::att::uuid uuid(uuid_base);
    uuid_set_service(uuid, service);
    return uuid;
}

ble::att::uuid& uuid_characteristic(ble::att::uuid& uuid,
                                    services        service,
                                    characteristics characteristic)
{
    uuid = uuid_base;
    uuid_set_service(uuid, service);
    uuid_set_characteristic(uuid, characteristic);
    return uuid;
}

ble::att::uuid uuid_characteristic(services        service,
                                   characteristics characteristic)
{
    ble::att::uuid uuid(uuid_base);
    uuid_set_service(uuid, service);
    uuid_set_characteristic(uuid, characteristic);
    return uuid;
}

} // namespace custom
} // namespace service
} // namespace ble
