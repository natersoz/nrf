/**
 * @file ble/gattc_event_observer.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 *
 * Generic GATTC BLE event observer default implementation.
 */

#include "ble/profile_connectable.h"
#include "ble/gattc_event_observer.h"
#include "ble/gattc_operations.h"

namespace ble
{
namespace gattc
{

void event_observer::handle_indication(
    uint16_t                    connection_handle,
    ble::att::error_code        error_code,
    uint16_t                    error_handle,
    uint16_t                    attribute_handle,
    void const*                 data,
    ble::att::length_t          length)
{
    (void)error_code;
    (void)error_handle;
    (void)data;
    (void)length;

    ble::profile::connectable* connectable = this->get_connectable();
    if (connectable and connectable->gattc.operations)
    {
        connectable->gattc.operations->handle_value_confirm(connection_handle,
                                                            attribute_handle);
    }
}

} // namespace gattc
} // namespace ble
