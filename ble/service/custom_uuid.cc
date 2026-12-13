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

/// The custom base UUID 0000CCCC-SSSS-494C-86C6-052628E7D83F;
/// @see custom_uuid.h for the layout.
static constexpr boost::uuids::uuid const uuid_base
{{
    0x00, 0x00,
    0x00, 0x00,     // The characteristic value.
    0x00, 0x00,     // The service value.
    0x49, 0x4C,     // Fixed.
    0x86, 0xC6,
    0x05, 0x26, 0x28, 0xE7, 0xD8, 0x3F
}};

static void uuid_set_u16(ble::att::uuid& uuid, std::size_t offset, uint16_t value)
{
    uint8_t *uuid_ptr = uuid.begin() + offset;
    *uuid_ptr++ = static_cast<uint8_t>(value >>  8u);
    *uuid_ptr++ = static_cast<uint8_t>(value >>  0u);
}

ble::att::uuid uuid_service(services service)
{
    ble::att::uuid uuid(uuid_base);
    uuid_set_u16(uuid, 4u, static_cast<uint16_t>(service));
    return uuid;
}

ble::att::uuid uuid_characteristic(services        service,
                                   characteristics characteristic)
{
    ble::att::uuid uuid = uuid_service(service);
    uuid_set_u16(uuid, 2u, static_cast<uint16_t>(characteristic));
    return uuid;
}

} // namespace custom
} // namespace service
} // namespace ble
