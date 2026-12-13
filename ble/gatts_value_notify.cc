/**
 * @file ble/gatts_value_notify.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/gatts_value_notify.h"
#include "ble/gatt_service.h"
#include "ble/gatts_operations.h"
#include "ble/profile_connectable.h"
#include "project_assert.h"

namespace ble
{
namespace gatts
{

std::errc value_notify(ble::gatt::characteristic&   characteristic,
                       ble::gatt::cccd const&       cccd,
                       void const*                  data,
                       ble::att::length_t           length)
{
    // The CCCD decides whether the value is sent: it must be this
    // characteristic's.
    ASSERT(cccd.characteristic_ptr == &characteristic);

    ble::gatt::service* const service = characteristic.service();
    ble::profile::connectable* const connectable =
        service ? service->connectable() : nullptr;

    if ((connectable == nullptr) or
        (connectable->gatts.operations == nullptr) or
        (not connectable->gap.is_connected()))
    {
        return std::errc::not_connected;
    }

    uint16_t const connection_handle = connectable->gap.get_connection_handle();

    if (cccd.notifications_enabled())
    {
        return connectable->gatts.operations->notify(
            connection_handle, characteristic.value_handle, 0u, length, data);
    }

    if (cccd.indications_enabled())
    {
        return connectable->gatts.operations->indicate(
            connection_handle, characteristic.value_handle, 0u, length, data);
    }

    return std::errc::operation_not_permitted;
}

} // namespace gatts
} // namespace ble
