/**
 * @file nordic_ble_gattc_discovery_observable.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Provide attachment and notifications for the ble::gattc::discovery_observer
 * class into the Nordic BLE observables.
 */

#include "ble/att.h"
#include "ble/nordic_ble_att.h"
#include "ble/nordic_ble_event_observer.h"

#include <ble_gatt.h>

#include "logger.h"
#include "project_assert.h"

#include <cstdint>
#include <iterator>

namespace nordic
{

namespace
{

/**
 * Responses which contain no items are reported to the observer as errors.
 */
ble::att::error_code empty_response_error(ble_gattc_evt_t const& event_data)
{
    ble::att::error_code const error_code =
        nordic::to_att_error_code(event_data.gatt_status);

    return (error_code == ble::att::error_code::success)
        ? ble::att::error_code::attribute_not_found : error_code;
}

/// The number of items in the response. Error responses have none.
uint16_t item_count(ble_gattc_evt_t const& event_data, uint16_t count)
{
    return (event_data.gatt_status == BLE_GATT_STATUS_SUCCESS) ? count : 0u;
}

} // anonymous namespace

void ble_discovery_response(ble::gattc::discovery_observer& observer,
                            enum BLE_GATTC_EVTS             event_type,
                            ble_gattc_evt_t const&          event_data)
{
    logger &logger = logger::instance();

    switch (event_type)
    {
    case BLE_GATTC_EVT_PRIM_SRVC_DISC_RSP:
    {
        logger.debug("BLE_GATTC_EVT_PRIM_SRVC_DISC_RSP: count: %u",
                     event_data.params.prim_srvc_disc_rsp.count);
        uint16_t const count = item_count(
            event_data, event_data.params.prim_srvc_disc_rsp.count);

        if (count == 0u)
        {
            observer.service_discovered(
                event_data.conn_handle,
                empty_response_error(event_data),
                event_data.error_handle,
                ble::att::handle_range(ble::att::handle_invalid,
                                       ble::att::handle_invalid),
                ble::att::uuid(),
                true);
        }

        for (uint16_t iter = 0u; iter < count; ++iter)
        {
            ble_gattc_service_t const* service =
                &event_data.params.prim_srvc_disc_rsp.services[iter];

            ble::att::uuid const uuid = nordic::to_att_uuid(service->uuid);

            char uuid_char_buffer[ble::att::uuid::conversion_length];
            uuid.to_chars(std::begin(uuid_char_buffer), std::end(uuid_char_buffer));

            logger.debug("BLE_GATTC_EVT_PRIM_SRVC_DISC_RSP[0x%04x:0x%04x]: %s",
                         service->handle_range.start_handle,
                         service->handle_range.end_handle,
                         uuid_char_buffer);

            observer.service_discovered(
                event_data.conn_handle,
                nordic::to_att_error_code(event_data.gatt_status),
                event_data.error_handle,
                ble::att::handle_range(service->handle_range.start_handle,
                                       service->handle_range.end_handle),
                uuid,
                iter + 1u >= count);
        }
        break;
    }

    case BLE_GATTC_EVT_REL_DISC_RSP:
    {
        // Relationship Discovery Response event.
        // See ble_gattc_evt_rel_disc_rsp_t.
        uint16_t const count = item_count(
            event_data, event_data.params.rel_disc_rsp.count);

        if (count == 0u)
        {
            observer.relationship_discovered(
                event_data.conn_handle,
                empty_response_error(event_data),
                event_data.error_handle,
                ble::att::handle_range(ble::att::handle_invalid,
                                       ble::att::handle_invalid),
                ble::att::handle_invalid,
                ble::att::uuid(),
                true);
        }

        for (uint16_t iter = 0u; iter < count; ++iter)
        {
            ble_gattc_include_t const* include_disc_rsp =
                &event_data.params.rel_disc_rsp.includes[iter];

            ble_gattc_service_t const* service = &include_disc_rsp->included_srvc;

            ble::att::uuid const uuid = nordic::to_att_uuid(service->uuid);

            char uuid_char_buffer[ble::att::uuid::conversion_length];
            uuid.to_chars(std::begin(uuid_char_buffer), std::end(uuid_char_buffer));

            logger.debug("BLE_GATTC_EVT_REL_DISC_RSP[0x%04x:0x%04x]: incl: 0x%04x, %s",
                         service->handle_range.start_handle,
                         service->handle_range.end_handle,
                         include_disc_rsp->handle,
                         uuid_char_buffer);

            observer.relationship_discovered(
                event_data.conn_handle,
                nordic::to_att_error_code(event_data.gatt_status),
                event_data.error_handle,
                ble::att::handle_range(service->handle_range.start_handle,
                                       service->handle_range.end_handle),
                include_disc_rsp->handle,
                uuid,
                iter + 1u >= count);
        }
        break;
    }

    case BLE_GATTC_EVT_CHAR_DISC_RSP:
    {
        // Characteristic Discovery Response event.
        // See ble_gattc_evt_char_disc_rsp_t.
        uint16_t const count = item_count(
            event_data, event_data.params.char_disc_rsp.count);

        if (count == 0u)
        {
            ble::gatt::properties const properties;
            ble::att::uuid uuid;

            observer.characteristic_discovered(
                event_data.conn_handle,
                empty_response_error(event_data),
                event_data.error_handle,
                ble::att::handle_invalid,
                ble::att::handle_invalid,
                uuid,
                properties,
                true);
        }

        for (uint16_t iter = 0u; iter < count; ++iter)
        {
            ble_gattc_char_t const* char_disc_rsp =
                &event_data.params.char_disc_rsp.chars[iter];

            ble::att::uuid const uuid = nordic::to_att_uuid(char_disc_rsp->uuid);

            char uuid_char_buffer[ble::att::uuid::conversion_length];
            uuid.to_chars(std::begin(uuid_char_buffer), std::end(uuid_char_buffer));

            ble::gatt::properties const properties = nordic::to_att_properties(
                char_disc_rsp->char_props,
                char_disc_rsp->char_ext_props != 0u);

            logger.debug("BLE_GATTC_EVT_CHAR_DISC_RSP: "
                         "decl: 0x%04x, value: 0x%04x, props: 0x%04x, %s",
                         char_disc_rsp->handle_decl,
                         char_disc_rsp->handle_value,
                         properties.get(),
                         uuid_char_buffer);

            observer.characteristic_discovered(
                event_data.conn_handle,
                nordic::to_att_error_code(event_data.gatt_status),
                event_data.error_handle,
                char_disc_rsp->handle_decl,
                char_disc_rsp->handle_value,
                uuid,
                properties,
                iter + 1u >= count);
        }
        break;
    }

    case BLE_GATTC_EVT_DESC_DISC_RSP:
    {
        // Descriptor Discovery Response event.
        // See ble_gattc_evt_desc_disc_rsp_t.
        uint16_t const count = item_count(
            event_data, event_data.params.desc_disc_rsp.count);

        if (count == 0u)
        {
            // An error response (e.g. attribute_not_found) carries no
            // descriptors; the observer must still be told so that
            // descriptor discovery can proceed.
            ble::att::uuid const uuid;

            observer.descriptor_discovered(
                event_data.conn_handle,
                empty_response_error(event_data),
                event_data.error_handle,
                ble::att::handle_invalid,
                uuid,
                true);
        }

        for (uint16_t iter = 0u; iter < count; ++iter)
        {
            ble_gattc_desc_t const* desc_disc_rsp =
                &event_data.params.desc_disc_rsp.descs[iter];

            ble::att::uuid const uuid = nordic::to_att_uuid(desc_disc_rsp->uuid);

            char uuid_char_buffer[ble::att::uuid::conversion_length];
            uuid.to_chars(std::begin(uuid_char_buffer), std::end(uuid_char_buffer));

            logger.debug("BLE_GATTC_EVT_DESC_DISC_RSP[0x%04x]: %s",
                         desc_disc_rsp->handle, uuid_char_buffer);

            observer.descriptor_discovered(
                event_data.conn_handle,
                nordic::to_att_error_code(event_data.gatt_status),
                event_data.error_handle,
                desc_disc_rsp->handle,
                uuid,
                iter + 1u >= count);
        }
        break;
    }

    case BLE_GATTC_EVT_ATTR_INFO_DISC_RSP:
    {
        // Attribute Information Response event.
        // See ble_gattc_evt_attr_info_disc_rsp_t.
        ble_gattc_evt_attr_info_disc_rsp_t const& response =
            event_data.params.attr_info_disc_rsp;
        uint16_t const count = item_count(event_data, response.count);

        // This must precede the format check: an error response has no format.
        if (count == 0u)
        {
            observer.attribute_discovered(
                event_data.conn_handle,
                empty_response_error(event_data),
                event_data.error_handle,
                ble::att::handle_invalid,
                ble::att::uuid(),
                true);
            break;
        }

        if ((response.format != BLE_GATTC_ATTR_INFO_FORMAT_16BIT) and
            (response.format != BLE_GATTC_ATTR_INFO_FORMAT_128BIT))
        {
            logger.error("unknown Nordic attribute uuid discovery format: %u",
                         response.format);
            ASSERT(0);
            break;
        }

        for (uint16_t iter = 0u; iter < count; ++iter)
        {
            bool const is_uuid_16 =
                (response.format == BLE_GATTC_ATTR_INFO_FORMAT_16BIT);

            uint16_t const gatt_handle = is_uuid_16
                ? response.info.attr_info16[iter].handle
                : response.info.attr_info128[iter].handle;

            ble::att::uuid const uuid = is_uuid_16
                ? ble::att::uuid(response.info.attr_info16[iter].uuid.uuid)
                : nordic::to_att_uuid(response.info.attr_info128[iter].uuid);

            char uuid_char_buffer[ble::att::uuid::conversion_length];
            uuid.to_chars(std::begin(uuid_char_buffer), std::end(uuid_char_buffer));

            logger.debug("BLE_GATTC_EVT_ATTR_INFO_DISC_RSP[0x%04x]: %s",
                         gatt_handle, uuid_char_buffer);

            observer.attribute_discovered(
                event_data.conn_handle,
                nordic::to_att_error_code(event_data.gatt_status),
                event_data.error_handle,
                gatt_handle,
                uuid,
                iter + 1u >= count);
        }
        break;
    }

    default:
        break;
    }
}

} // namespace nordic
