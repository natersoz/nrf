/**
 * @file ble/gatts_value_notify.h
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/att.h"
#include "ble/gatt_characteristic.h"
#include "ble/gatt_descriptors.h"

#include <system_error>

namespace ble
{
namespace gatts
{

/**
 * Send the value of a characteristic to the client, if the client has enabled
 * it: by a notification or else by an indication.
 *
 * @param characteristic The characteristic, which must be part of a service
 *                       which has been added to a connectable.
 * @param cccd           The CCCD of the characteristic; asserted.
 * @param data           The value to send. @see gatts::operations::notify().
 * @param length         The length of the value in octets.
 *
 * @return std::errc     The result of gatts::operations::notify() or indicate().
 * @retval std::errc{}    The value was queued to be sent.
 * @retval std::errc::not_connected There is no client.
 * @retval std::errc::operation_not_permitted The client has enabled neither
 *         notifications nor indications.
 * @retval std::errc::resource_unavailable_try_again The notification queue is
 *         full, or an ATT MTU exchange is ongoing; @see is_send_pending().
 * @retval std::errc::device_or_resource_busy An indication awaits its
 *         confirmation; @see is_send_pending().
 * @retval std::errc::permission_denied The client's system attributes, such
 *         as its CCCD values, have not yet been set.
 * @retval std::errc::timed_out A GATT procedure timed out; nothing more can be
 *         sent on this connection.
 *
 * @note The stored value of the characteristic may be updated by the stack
 * even when the value is not sent.
 */
std::errc value_notify(ble::gatt::characteristic&   characteristic,
                       ble::gatt::cccd const&       cccd,
                       void const*                  data,
                       ble::att::length_t           length);

/**
 * @return true if the value was not sent since a prior one has yet to be sent,
 *         or confirmed; it may be sent later.
 */
inline bool is_send_pending(std::errc error)
{
    return (error == std::errc::resource_unavailable_try_again) or
           (error == std::errc::device_or_resource_busy);
}

} // namespace gatts
} // namespace ble
