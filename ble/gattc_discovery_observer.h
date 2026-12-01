/**
 * @file ble/gattc_discovery_observer.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/att.h"
#include "ble/gatt_declaration.h"
#include "ble/uuid.h"

#include <cstdint>

namespace ble
{
namespace gattc
{

/**
 * @interface discovery_observer
 * An interface for defining how a class can acquire GATT discovery response
 * messages: services, relationships (included services), characteristics,
 * descriptors and attributes.
 *
 * Each *_discovered() method is called once for each item in a response.
 * - response_end is true for the last item of the response. It does not mean
 *   that the discovery procedure has ended; the observer continues it by
 *   requesting the remainder of the handle range.
 * - A response which contains no items, including every error response, is
 *   reported by one call with gatt_error other than success and response_end
 *   true. The item handles are then ble::att::handle_invalid, and the
 *   uuid and properties are not meaningful.
 *   When there is nothing (more) to be found within the requested handle range
 *   gatt_error is ble::att::error_code::attribute_not_found.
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
        ble::att::error_code        gatt_error,
        uint16_t                    gatt_handle_error,
        ble::att::handle_range      gatt_handle_range,
        ble::att::uuid const&       uuid,
        bool                        response_end) = 0;

    /**
     * @param gatt_handle_range   The handle range of the included service.
     * @param gatt_handle_include The handle of the include declaration.
     * @param uuid                The uuid of the included service.
     */
    virtual void relationship_discovered(
        uint16_t                    connection_handle,
        ble::att::error_code        gatt_error,
        uint16_t                    gatt_handle_error,
        ble::att::handle_range      gatt_handle_range,
        uint16_t                    gatt_handle_include,
        ble::att::uuid const&       uuid,
        bool                        response_end) = 0;

    /**
     * @param properties The characteristic properties. If properties::extended
     *        is set then the characteristic has an extended properties
     *        descriptor; its value (write_reliable, write_aux) is not read by
     *        discovery.
     */
    virtual void characteristic_discovered(
        uint16_t                    connection_handle,
        ble::att::error_code        gatt_error,
        uint16_t                    gatt_handle_error,
        uint16_t                    gatt_handle_declaration,
        uint16_t                    gatt_handle_value,
        ble::att::uuid const&       uuid,
        ble::gatt::properties       properties,
        bool                        response_end) = 0;

    virtual void descriptor_discovered(
        uint16_t                    connection_handle,
        ble::att::error_code        gatt_error,
        uint16_t                    gatt_handle_error,
        uint16_t                    gatt_handle_descriptor,
        ble::att::uuid const&       uuid,
        bool                        response_end) = 0;

    virtual void attribute_discovered(
        uint16_t                    connection_handle,
        ble::att::error_code        gatt_error,
        uint16_t                    gatt_handle_error,
        uint16_t                    gatt_handle_attribute,
        ble::att::uuid const&       uuid,
        bool                        response_end) = 0;

    /**
     * The outstanding discovery request on this connection has ended without
     * a response: an ATT timeout or a disconnect. No further *_discovered() calls will be
     * made for that request.
     */
    virtual void discovery_failed(
        uint16_t                    connection_handle,
        ble::att::error_code        gatt_error) = 0;
};

} // namespace gattc
} // namespace ble

