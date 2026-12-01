/**
 * @file ble/gatts_operations.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Generic GATTS BLE commands, response, indication, notification methods.
 */

#pragma once

#include <cstdint>
#include <system_error>

#include "ble/att.h"
#include "ble/gatt_service.h"

#include "ble/profile_connectable_accessor.h"

namespace ble
{
namespace gatts
{

class operations: public ble::profile::connectable_accessor
{
public:
    virtual ~operations()                       = default;

    operations()                                = default;
    operations(operations const&)               = delete;
    operations(operations &&)                   = delete;
    operations& operator=(operations const&)    = delete;
    operations& operator=(operations&&)         = delete;

    /**
     * Send a GATT characteristic notification.
     *
     * @param connection_handle The connection to notify.
     * @param attribute_handle  The characteristic value handle.
     * @param offset            The offset within the characteristic value.
     * @param length            The length of the data in octets. At most the
     *                          ATT MTU - 3 octets of the value are sent.
     * @param data              The characteristic value, which is updated prior
     *                          to being sent. If nullptr then the current value
     *                          is sent.
     *
     * @return std::errc        Whether the notification was queued for sending.
     * @retval std::errc::resource_unavailable_try_again The queue is full. Retry
     *         after event_observer::handle_value_notifications_tx_completed().
     * @retval std::errc::state_not_recoverable The client has not enabled
     *         notifications, or an MTU exchange is in progress.
     * @retval std::errc::permission_denied The CCCD of the client is not known.
     * @retval std::errc::not_connected The connection handle is not valid.
     *
     * @note The characteristic value may be updated even when an error occurs.
     */
    virtual std::errc notify(
        uint16_t            connection_handle,
        uint16_t            attribute_handle,
        att::length_t       offset,
        att::length_t       length,
        void const*         data) = 0;

    /**
     * Send a GATT characteristic indication, which the client confirms.
     * The parameters and errors are those of notify(). In addition:
     *
     * @retval std::errc::device_or_resource_busy An indication has yet to be
     *         confirmed. Retry after event_observer::handle_value_confirmation().
     */
    virtual std::errc indicate(
        uint16_t            connection_handle,
        uint16_t            attribute_handle,
        att::length_t       offset,
        att::length_t       length,
        void const*         data) = 0;

    /**
     * Respond to a read authorization request.
     * This call should only be made in response to a GATTS event
     * read_authorization_request().
     *
     * @param connection_handle
     * @param attribute_handle
     * @param error_code        success to allow the read, otherwise the error
     *                          which is sent to the client.
     * @param attribute_update  If true, then the offset, length and data are
     *                          used to update the attribute value prior to it
     *                          being read. If false, the current attribute value
     *                          is read.
     */
    virtual std::errc read_authorize_reply(
        uint16_t            connection_handle,
        uint16_t            attribute_handle,
        att::error_code     error_code,
        bool                attribute_update,
        att::length_t       offset,
        att::length_t       length,
        void const*         data) = 0;

    /**
     * Respond to a write authorization request.
     * This call should only be made in response to a GATTS event
     * write_authorization_request().
     *
     * @param connection_handle
     * @param attribute_handle
     * @param error_code        success to allow the write, otherwise the error
     *                          which is sent to the client.
     * @param attribute_update  If true, then the offset, length and data are
     *                          written to the attribute value.
     * @note  The BLE stack may require that the data be provided in order to
     *        allow a write; the Nordic softdevice does. Then attribute_update is
     *        taken to be true.
     */
    virtual std::errc write_authorize_reply(
        uint16_t            connection_handle,
        uint16_t            attribute_handle,
        att::error_code     error_code,
        bool                attribute_update,
        att::length_t       offset,
        att::length_t       length,
        void const*         data) = 0;

    /**
     * Reply to an MTU request from the GATTC (client) by the GATTS (server).
     *
     * @param connection_handle
     * @param att_mtu_length
     */
    virtual std::errc exchange_mtu_reply(
        uint16_t            connection_handle,
        att::length_t       att_mtu_length) = 0;

    /**
     * Add a GATT service.
     *
     * @param service The ble::gatt:: service to add.
     * The service must be fully constructed with the correct uuid, etc.
     *
     * @return ble::gatts::error_code
     */
    virtual std::errc service_add(
        ble::gatt::service& service) = 0;
};

} // namespace gatts
} // namespace ble

