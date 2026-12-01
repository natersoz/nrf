/**
 * @file ble/gattc_discovery_observer.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/att.h"
#include "ble/gatt_declaration.h"
#include "ble/uuid.h"

namespace ble
{
namespace gattc
{

/**
 * @interface discovery_observer
 * An interface for defining how a class can acquire service discovery response
 * messages.
 *
 * Each *_discovered() method is called once for each item in a response.
 * - response_end is true for the last item of the response. It does not mean
 *   that the discovery procedure has ended; the observer continues it by
 *   requesting the remainder of the handle range.
 * - A response which contains no items, including every error response, is
 *   reported by one call with error_code other than success and response_end
 *   true. The item handles, uuid and properties are then not meaningful.
 *   When there is nothing (more) to be found within the requested handle range
 *   error_code is ble::att::error_code::attribute_not_found.
 * - The uuid is valid only for the duration of the call; copy it.
 *   A nil uuid (uuid.is_nil()) reported with success means that the item exists
 *   but the BLE stack could not determine its 128-bit UUID.
 * - Calls may be made in BLE ISR context, and may be made for any connection;
 *   the observer must check connection_handle.
 */
class discovery_observer
{
public:
    virtual ~discovery_observer()                            = default;

    discovery_observer()                                     = default;
    discovery_observer(discovery_observer const&)            = delete;
    discovery_observer(discovery_observer &&)                = delete;
    discovery_observer& operator=(discovery_observer const&) = delete;
    discovery_observer& operator=(discovery_observer&&)      = delete;

    virtual void service_discovered(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    gatt_handle_error,
        uint16_t                    gatt_handle_first,
        uint16_t                    gatt_handle_last,
        ble::att::uuid const&       uuid,
        bool                        response_end) = 0;

    virtual void relationship_discovered(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    gatt_handle_error,
        uint16_t                    gatt_handle_first,
        uint16_t                    gatt_handle_last,
        uint16_t                    service_handle,
        ble::att::uuid const&       uuid,
        bool                        response_end) = 0;

    virtual void characteristic_discovered(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    gatt_handle_error,
        uint16_t                    gatt_handle_declaration,
        uint16_t                    gatt_handle_value,
        ble::att::uuid const&       uuid,
        ble::gatt::properties       properties,
        bool                        response_end) = 0;

    virtual void descriptor_discovered(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    gatt_handle_error,
        uint16_t                    gatt_handle_descriptor,
        ble::att::uuid const&       uuid,
        bool                        response_end) = 0;

    virtual void attribute_discovered(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    gatt_handle_error,
        uint16_t                    gatt_handle_attribute,
        ble::att::uuid const&       uuid,
        bool                        response_end) = 0;

    /**
     * The outstanding discovery request on this connection has ended without
     * a response, e.g. an ATT timeout. No further *_discovered() calls will be
     * made for that request.
     */
    virtual void discovery_failed(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code) = 0;
};

} // namespace gattc
} // namespace ble

