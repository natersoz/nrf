/**
 * @file ble/nordic_ble_gatts_operations.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/nordic_ble_gatts_operations.h"
#include "ble/nordic_ble_att.h"
#include "ble/nordic_ble_gatts.h"
#include "nordic_error.h"
#include "logger.h"
#include "project_assert.h"

#include <ble_gatts.h>

#include <cstring>

namespace nordic
{

/**
 * Send a notification or an indication.
 *
 * @param type BLE_GATT_HVX_NOTIFICATION or BLE_GATT_HVX_INDICATION.
 */
static std::errc handle_value_send(uint8_t              type,
                                   uint16_t             connection_handle,
                                   uint16_t             attribute_handle,
                                   ble::att::length_t   offset,
                                   ble::att::length_t   length,
                                   void const*          data)
{
    // The softdevice sets this to the length written to the attribute, which is
    // zero when data is nullptr. It is not the length sent.
    uint16_t length_written = length;

    ble_gatts_hvx_params_t const hvx_params = {
        .handle  = attribute_handle,
        .type    = type,
        .offset  = offset,
        .p_len   = &length_written,
        .p_data  = static_cast<uint8_t const*>(data)
    };

    uint32_t const error_code = sd_ble_gatts_hvx(connection_handle, &hvx_params);

    char const* const name =
        (type == BLE_GATT_HVX_NOTIFICATION) ? "notify" : "indicate";

    // A full queue is expected when sending quickly. NRF_ERROR_INVALID_STATE
    // is returned while an ATT MTU exchange is ongoing. Neither is an error:
    // the value may be sent later.
    bool const is_pending = (error_code == NRF_ERROR_RESOURCES) or
                            (error_code == NRF_ERROR_INVALID_STATE);

    logger::level const level =
        ((error_code == NRF_SUCCESS) or is_pending) ? logger::level::debug
                                                    : logger::level::warning;

    logger::instance().write(
        level, "%s: sd_ble_gatts_hvx(c: 0x%04x, h: 0x%04x, ptr: 0x%p, len: %u): 0x%04x '%s'",
        name, connection_handle, attribute_handle, data, length,
        error_code, nordic_error_string(error_code));

    if (is_pending)
    {
        // @see ble::gatts::is_send_pending().
        return std::errc::resource_unavailable_try_again;
    }

    return nordic_to_system_error(error_code);
}

std::errc ble_gatts_operations::notify(
    uint16_t                connection_handle,
    uint16_t                attribute_handle,
    ble::att::length_t      offset,
    ble::att::length_t      length,
    void const*             data)
{
    return handle_value_send(BLE_GATT_HVX_NOTIFICATION,
                             connection_handle, attribute_handle,
                             offset, length, data);
}

std::errc ble_gatts_operations::indicate(
    uint16_t                connection_handle,
    uint16_t                attribute_handle,
    ble::att::length_t      offset,
    ble::att::length_t      length,
    void const*             data)
{
    return handle_value_send(BLE_GATT_HVX_INDICATION,
                             connection_handle, attribute_handle,
                             offset, length, data);
}

/**
 * Reply to an authorization request.
 *
 * @param type BLE_GATTS_AUTHORIZE_TYPE_READ or BLE_GATTS_AUTHORIZE_TYPE_WRITE.
 */
static std::errc authorize_reply(uint8_t                type,
                                 uint16_t               connection_handle,
                                 ble::att::error_code   error_code,
                                 bool                   attribute_update,
                                 ble::att::length_t     offset,
                                 ble::att::length_t     length,
                                 void const*            data)
{
    // The client must be sent an ATT error. Anything which is not, such as
    // ble::att::error_code::unknown, could be refused by the softdevice.
    bool const is_att_error =
        (error_code <= ble::att::error_code::out_of_range);

    ble_gatts_authorize_params_t const params = {
        .gatt_status    = from_att_error_code(
            is_att_error ? error_code : ble::att::error_code::unlikely_error),
        .update         = attribute_update,
        .offset         = offset,
        .len            = length,
        .p_data         = static_cast<uint8_t const*>(data)
    };

    ble_gatts_rw_authorize_reply_params_t reply;
    memset(&reply, 0, sizeof(reply));
    reply.type = type;
    if (type == BLE_GATTS_AUTHORIZE_TYPE_READ)
    {
        reply.params.read = params;
    }
    else
    {
        reply.params.write = params;
    }

    uint32_t const error = sd_ble_gatts_rw_authorize_reply(connection_handle, &reply);
    if (error != NRF_SUCCESS)
    {
        // This is not fatal. The connection may already have been lost.
        logger::instance().error(
            "sd_ble_gatts_rw_authorize_reply(c: 0x%04x) failed: 0x%04x '%s'",
            connection_handle, error, nordic_error_string(error));
    }

    return nordic_to_system_error(error);
}

std::errc ble_gatts_operations::read_authorize_reply(
    uint16_t                connection_handle,
    uint16_t                attribute_handle,
    ble::att::error_code    error_code,
    bool                    attribute_update,
    ble::att::length_t      offset,
    ble::att::length_t      length,
    void const*             data)
{
    (void)attribute_handle;
    return authorize_reply(BLE_GATTS_AUTHORIZE_TYPE_READ, connection_handle,
                           error_code, attribute_update, offset, length, data);
}

std::errc ble_gatts_operations::write_authorize_reply(
    uint16_t                connection_handle,
    uint16_t                attribute_handle,
    ble::att::error_code    error_code,
    bool                    attribute_update,
    ble::att::length_t      offset,
    ble::att::length_t      length,
    void const*             data)
{
    (void)attribute_handle;

    // When allowing a write the softdevice requires that the data be provided.
    bool const update =
        attribute_update or (error_code == ble::att::error_code::success);

    return authorize_reply(BLE_GATTS_AUTHORIZE_TYPE_WRITE, connection_handle,
                           error_code, update, offset, length, data);
}

std::errc ble_gatts_operations::exchange_mtu_reply(
        uint16_t                connection_handle,
        ble::att::length_t      att_mtu_length)
{
    uint32_t const error_code =
        sd_ble_gatts_exchange_mtu_reply(connection_handle, att_mtu_length);

    if (error_code != NRF_SUCCESS)
    {
        // This is not fatal. The connection may already have been lost.
        logger::instance().error(
            "sd_ble_gatts_exchange_mtu_reply(c: 0x%04x, mtu: %u) failed: 0x%04x '%s'",
            connection_handle, att_mtu_length, error_code,
            nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

std::errc ble_gatts_operations::service_add(
    ble::gatt::service& service)
{
    uint32_t const error_code = gatts_service_add(service);
    ASSERT(error_code == NRF_SUCCESS);
    return nordic_to_system_error(error_code);
}

} // namespace nordic
