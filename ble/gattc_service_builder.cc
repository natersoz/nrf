/**
 * @file ble/gattc_service_builder.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * BLE GATT Client Service Discovery.
 */

#include "ble/uuid.h"
#include "ble/gatt_service_container.h"
#include "ble/gattc_service_builder.h"

#include "std_error.h"
#include "logger.h"
#include "project_assert.h"

#include <algorithm>

/**
 * @todo
 * + When the GATT service changed 0x1801 indication (not notification) is
 *   received clear all handles within the range and repopulate.
 *   It appears that the indication value is [handle_start:handle_stop].
 * + Ignoring secondary and relationship discovery for now.
 *   Transitioning from primary service discovery to characteristics discovery.
 *   See code line:
 *          logger.info("service discovery complete");
 */

namespace ble
{
namespace gattc
{

/**
 * Map a discovered descriptor UUID to its attribute type. Only 16-bit
 * Bluetooth SIG UUIDs (such as the CCCD 0x2902) map to an attribute type;
 * other UUIDs map to attribute_type::undefined.
 */
static ble::gatt::attribute_type descriptor_type(ble::att::uuid const& uuid)
{
    bool const is_uuid_16 =
        uuid.is_ble() && (uuid.data[0] == 0u) && (uuid.data[1] == 0u);

    return is_uuid_16
        ? static_cast<ble::gatt::attribute_type>(uuid.get_u16())
        : ble::gatt::attribute_type::undefined;
}

std::errc service_builder::discover_services(
    uint16_t                            connection_handle,
    ble::gatt::service_container&       svc_container,
    uint16_t                            gatt_handle_first,
    uint16_t                            gatt_handle_last,
    service_builder::completion_notify* notify)
{
    return this->discovery_start(
        &ble::gattc::discovery_operations::discover_primary_services,
        connection_handle, svc_container,
        gatt_handle_first, gatt_handle_last, notify);
}

std::errc service_builder::discover_attributes(
    uint16_t                            connection_handle,
    ble::gatt::service_container&       svc_container,
    uint16_t                            gatt_handle_first,
    uint16_t                            gatt_handle_last,
    service_builder::completion_notify* notify)
{
    return this->discovery_start(
        &ble::gattc::discovery_operations::discover_attributes,
        connection_handle, svc_container,
        gatt_handle_first, gatt_handle_last, notify);
}

std::errc service_builder::discovery_start(
    discovery_request                   request,
    uint16_t                            connection_handle,
    ble::gatt::service_container&       svc_container,
    uint16_t                            gatt_handle_first,
    uint16_t                            gatt_handle_last,
    service_builder::completion_notify* notify)
{
    logger& logger = logger::instance();

    if (this->discovery_in_progress)
    {
        logger.warn("service_builder: discovery already in progress");
        return std::errc::operation_in_progress;
    }

    if ((this->service_container != nullptr) &&
        (this->service_container != &svc_container) &&
        (not this->service_container->empty()))
    {
        // The services from a previous discovery must be returned to the
        // free lists first; otherwise release_services() would lose them.
        logger.warn("service_builder: previous services not released");
        return std::errc::device_or_resource_busy;
    }

    if (not svc_container.empty())
    {
        logger.warn("service_builder: service container is not empty");
        return std::errc::invalid_argument;
    }

    // Store the discovery state before issuing the request: the response is
    // delivered in BLE ISR context and may arrive before the request returns.
    ble::gatt::service_container* const container_prev = this->service_container;

    this->service_container             = &svc_container;
    this->discovery_connection          = connection_handle;
    this->discovery_handle_range.first  = gatt_handle_first;
    this->discovery_handle_range.second = gatt_handle_last;
    this->discovery_iterator            =
        ble::gatt::service_container::discovery_iterator();
    this->descriptor_handle_range.first  = ble::att::handle_invalid;
    this->descriptor_handle_range.second = ble::att::handle_invalid;
    this->completion_notification       = notify;
    this->discovery_in_progress         = true;

    std::errc const error = (this->service_discovery.*request)(
        connection_handle, gatt_handle_first, gatt_handle_last);

    if (not is_success(error))
    {
        // No discovery was started; restore the prior state. The client is
        // informed by the return value, not by a completion notification.
        this->service_container             = container_prev;
        this->discovery_connection          = ble::gap::handle_invalid;
        this->discovery_handle_range.first  = ble::att::handle_invalid;
        this->discovery_handle_range.second = ble::att::handle_invalid;
        this->completion_notification       = nullptr;
        this->discovery_in_progress         = false;
    }

    return error;
}

void service_builder::service_discovered(
    uint16_t                    connection_handle,
    ble::att::error_code        gatt_error,
    uint16_t                    gatt_handle_error,
    uint16_t                    gatt_handle_first,
    uint16_t                    gatt_handle_last,
    ble::att::uuid const&       uuid,
    bool                        response_end)
{
    logger& logger = logger::instance();

    char uuid_char_buffer[ble::att::uuid::conversion_length];
    uuid.to_chars(std::begin(uuid_char_buffer), std::end(uuid_char_buffer));

    if (not this->is_discovering(connection_handle))
    {
        // No discovery is in progress on this connection; ignore it.
        logger.warn("service discovered: 0x%04x: %s: not discovering",
                    gatt_handle_first, uuid_char_buffer);
        return;
    }

    if (gatt_error == ble::att::error_code::success)
    {
        logger.debug("service discovered: h: [0x%04x, 0x%04x]: %s",
                     gatt_handle_first, gatt_handle_last, uuid_char_buffer);

        if (this->free_list.services.empty())
        {
            // The service is dropped. Its characteristics will not be found
            // within any service since the service end handles are stored.
            logger.error(
                "service discovered: h: [0x%04x, 0x%04x]: %s, free list empty",
                gatt_handle_first, gatt_handle_last, uuid_char_buffer);
        }
        else
        {
            ble::gatt::service& service = this->free_list.services.front();
            this->free_list.services.pop_front();
            service.uuid = uuid;
            service.decl.attribute_type =
                ble::gatt::attribute_type::primary_service;
            service.decl.handle = gatt_handle_first;
            service.end_handle  = gatt_handle_last;
            this->service_container->push_back(service);
        }
    }
    else if (gatt_error == ble::att::error_code::attribute_not_found)
    {
        // This error indicates that there are no more services
        // to be found in the range requested. Set response_end and
        // gatt_handle_last to complete service discovery below.
        response_end = true;
        gatt_handle_last = ble::att::handle_maximum;
    }
    else
    {
        logger.warn("service_builder::service_discovered: [0x%04x, 0x%04x]: "
                    "%s: error: %u, gatt_handle: 0x%04x",
                    gatt_handle_first, gatt_handle_last, uuid_char_buffer,
                    gatt_error, gatt_handle_error);

        this->discovery_complete(gatt_error);
        return;
    }

    if (response_end)
    {
        uint16_t const gatt_handle_next = gatt_handle_last + 1u;
        if ((gatt_handle_last == ble::att::handle_maximum) ||
            (gatt_handle_next > this->discovery_handle_range.second))
        {
            // Service discovery complete. Begin characteristics discovery.
            /// @todo this should be relationship discovery.
            logger.debug("service discovery complete");
            std::errc const error =
                this->service_discovery.discover_characteristics(
                    connection_handle,
                    this->discovery_handle_range.first,
                    this->discovery_handle_range.second);

            if (not is_success(error))
            {
                logger.error("service_builder::discover_characteristics: "
                             "[0x%04x:0x%04x]: failed: %u",
                    this->discovery_handle_range.first,
                    this->discovery_handle_range.second, error);
                this->discovery_complete(ble::att::error_code::unknown);
            }
        }
        else
        {
            // Continue the discovery of services
            std::errc const error =
                this->service_discovery.discover_primary_services(
                    connection_handle,
                    gatt_handle_next,
                    this->discovery_handle_range.second);

            if (not is_success(error))
            {
                logger.error(
                    "service_builder::discover_primary_services: "
                    "[0x%04x:0x%04x]: failed: %u",
                    gatt_handle_next, this->discovery_handle_range.second,
                    error);
                this->discovery_complete(ble::att::error_code::unknown);
            }
        }
    }
}

void service_builder::relationship_discovered(
    uint16_t                    connection_handle,
    ble::att::error_code        gatt_error,
    uint16_t                    gatt_handle_error,
    uint16_t                    gatt_handle_first,
    uint16_t                    gatt_handle_last,
    uint16_t                    service_handle,
    ble::att::uuid const&       uuid,
    bool                        response_end)
{
    (void)connection_handle;
    (void)gatt_error;
    (void)gatt_handle_error;
    (void)gatt_handle_first;
    (void)gatt_handle_last;
    (void)service_handle;
    (void)uuid;
    (void)response_end;
}

void service_builder::characteristic_discovered(
    uint16_t                    connection_handle,
    ble::att::error_code        gatt_error,
    uint16_t                    gatt_handle_error,
    uint16_t                    gatt_handle_declaration,
    uint16_t                    gatt_handle_value,
    ble::att::uuid const&       uuid,
    ble::gatt::properties       properties,
    bool                        response_end)
{
    logger& logger = logger::instance();

    char uuid_char_buffer[ble::att::uuid::conversion_length];
    uuid.to_chars(std::begin(uuid_char_buffer), std::end(uuid_char_buffer));

    if (not this->is_discovering(connection_handle))
    {
        // No discovery is in progress on this connection; ignore it.
        logger.warn("characteristic discovered: 0x%04x: %s: not discovering",
                    gatt_handle_declaration, uuid_char_buffer);
        return;
    }

    if (gatt_error == ble::att::error_code::success)
    {
        logger.debug("characteristic discovered: h:[0x%04x, 0x%04x]: %s",
                     gatt_handle_declaration, gatt_handle_value,
                     uuid_char_buffer);

        ble::gatt::service* service =
            this->service_container->find_service_by_handle(
                gatt_handle_declaration);

        if (service)
        {
            if (this->free_list.characteristics.empty())
            {
                logger.error("characteristic discovered: h: [0x%04x, 0x%04x]: "
                             "%s, free list empty",
                             gatt_handle_declaration, gatt_handle_value,
                             uuid_char_buffer);
            }
            else
            {
                ble::gatt::attribute& list_node =
                    this->free_list.characteristics.front();
                this->free_list.characteristics.pop_front();

                ble::gatt::characteristic& characteristic =
                    static_cast<ble::gatt::characteristic&>(list_node);

                // Note that the default ctor for ble::gatt::characteristic has
                // set the attribute_type properly. Doing it here anyway.
                characteristic.uuid         = uuid;
                characteristic.value_handle = gatt_handle_value;
                characteristic.decl.handle  = gatt_handle_declaration;
                characteristic.decl.attribute_type =
                    ble::gatt::attribute_type::characteristic;
                characteristic.decl.properties = properties;
                service->characteristic_add(characteristic);
            }
        }
        else
        {
            logger.error("service handle association for 0x%04x not found",
                         gatt_handle_declaration);
        }
    }
    else if (gatt_error == ble::att::error_code::attribute_not_found)
    {
        // This error indicates that there are no more characteristics
        // to be found in the range requested. Set response_end and
        // gatt_handle_value to complete service discovery below.
        response_end = true;
        gatt_handle_value = ble::att::handle_maximum;
    }
    else
    {
        logger.warn("characteristic discovered: (0x%04x, 0x%04x): %s: "
                    "error: %u, gatt_handle: 0x%04x",
                    gatt_handle_declaration, gatt_handle_value,
                    uuid_char_buffer, gatt_error, gatt_handle_error);

        this->discovery_complete(gatt_error);
        return;
    }

    if (response_end)
    {
        uint16_t const gatt_handle_next = gatt_handle_value + 1u;
        if ((gatt_handle_value == ble::att::handle_maximum) ||
            (gatt_handle_next > this->discovery_handle_range.second))
        {
            // Characteristic discovery complete. Begin descriptors discovery.
            logger.debug("characteristic discovery complete");
            this->descriptors_discover_next(
                connection_handle, this->service_container->discovery_begin());
        }
        else
        {
            // Continue the discovery of characteristics
            std::errc const error =
                this->service_discovery.discover_characteristics(
                    connection_handle,
                    gatt_handle_next,
                    this->discovery_handle_range.second);

            if (not is_success(error))
            {
                logger.error("service_builder::discover_characteristics: "
                             "h: [0x%04x, 0x%04x]: failed: %u",
                             gatt_handle_next,
                             this->discovery_handle_range.second,
                             error);
                this->discovery_complete(ble::att::error_code::unknown);
            }
        }
    }
}

void service_builder::descriptor_discovered(
    uint16_t                    connection_handle,
    ble::att::error_code        gatt_error,
    uint16_t                    gatt_handle_error,
    uint16_t                    gatt_handle_descriptor,
    ble::att::uuid const&       uuid,
    bool                        response_end)
{
    logger& logger = logger::instance();

    char uuid_char_buffer[ble::att::uuid::conversion_length];
    uuid.to_chars(std::begin(uuid_char_buffer), std::end(uuid_char_buffer));

    if ((not this->is_discovering(connection_handle)) ||
        (this->service_container == nullptr) ||
        (this->discovery_iterator.service_container != this->service_container) ||
        (this->discovery_iterator == this->service_container->discovery_end()))
    {
        // No descriptor discovery is in progress on this connection.
        logger.warn("descriptor discovered: 0x%04x: %s: not discovering",
                    gatt_handle_descriptor, uuid_char_buffer);
        return;
    }

    if (gatt_error == ble::att::error_code::success)
    {
        logger.debug("descriptor discovered: 0x%04x: %s",
                     gatt_handle_descriptor, uuid_char_buffer);

        if (this->free_list.descriptors.empty())
        {
            logger.error("descriptor discovered: 0x%04x: %s, free list empty",
                         gatt_handle_descriptor, uuid_char_buffer);
        }
        else
        {
            ble::gatt::attribute& list_node =
                this->free_list.descriptors.front();
            this->free_list.descriptors.pop_front();

            ble::gatt::service_container::discovery_iterator::iterator_node
                const node = *this->discovery_iterator;

            ble::gatt::descriptor_base& descriptor =
                static_cast<ble::gatt::descriptor_base&>(list_node);
            descriptor.decl.handle          = gatt_handle_descriptor;
            descriptor.decl.attribute_type  = descriptor_type(uuid);
            descriptor.decl.properties      = ble::gatt::properties();
            descriptor.characteristic_ptr   = &node.characteristic;
            node.characteristic.descriptor_add(descriptor);
        }
    }
    else if (gatt_error == ble::att::error_code::attribute_not_found)
    {
        // This error indicates that there are no more descriptors
        // to be found in the range requested. Set response_end to true
        // to move on to the next characteristic below.
        response_end = true;
    }
    else
    {
        logger.warn("descriptor discovered: 0x%04x: %s: "
                    "error: %u, gatt_handle: 0x%04x",
                    gatt_handle_descriptor, uuid_char_buffer,
                    gatt_error, gatt_handle_error);

        this->discovery_complete(gatt_error);
        return;
    }

    if (response_end)
    {
        // A Find Information response holds only as many descriptors as fit
        // in the ATT MTU. Continue within this characteristic until its range
        // is exhausted, then move on to the next characteristic.
        bool const range_remains =
            (gatt_error == ble::att::error_code::success) &&
            (gatt_handle_descriptor < this->descriptor_handle_range.second);

        if (range_remains)
        {
            uint16_t const gatt_handle_next = gatt_handle_descriptor + 1u;
            this->descriptor_handle_range.first = gatt_handle_next;

            std::errc const error =
                this->service_discovery.discover_descriptors(
                    connection_handle,
                    this->descriptor_handle_range.first,
                    this->descriptor_handle_range.second);

            if (not is_success(error))
            {
                logger.error("service_builder::discover_descriptors: "
                             "h: [0x%04x, 0x%04x]: failed: %u",
                             this->descriptor_handle_range.first,
                             this->descriptor_handle_range.second, error);
                this->discovery_complete(ble::att::error_code::unknown);
            }
        }
        else
        {
            ble::gatt::service_container::discovery_iterator iter =
                this->discovery_iterator;
            ++iter;
            this->descriptors_discover_next(connection_handle, iter);
        }
    }
}

void service_builder::attribute_discovered(
    uint16_t                    connection_handle,
    ble::att::error_code        gatt_error,
    uint16_t                    gatt_handle_error,
    uint16_t                    gatt_handle_attribute,
    ble::att::uuid const&       uuid,
    bool                        response_end)
{
    logger& logger = logger::instance();

    char uuid_char_buffer[ble::att::uuid::conversion_length];
    uuid.to_chars(std::begin(uuid_char_buffer), std::end(uuid_char_buffer));

    if (not this->is_discovering(connection_handle))
    {
        // No discovery is in progress on this connection; ignore it.
        logger.warn("attribute discovered: 0x%04x: %s: not discovering",
                    gatt_handle_attribute, uuid_char_buffer);
        return;
    }

    if (gatt_error == ble::att::error_code::success)
    {
        logger.debug("attribute discovered: 0x%04x: %s",
                     gatt_handle_attribute, uuid_char_buffer);

        /// @todo Need to add an attributes free list.
        /// For now use the characteristics list. Change later:
        /// this->free_list.characteristics => this->free_list.attributes
        if (this->free_list.characteristics.empty())
        {
            logger.error("attribute discovered: 0x%04x: %s, free list empty",
                         gatt_handle_attribute, uuid_char_buffer);
        }
        else
        {
#if 0
            ble::gatt::attribute& attribute =
                this->free_list.characteristics.front();
            this->free_list.characteristics.pop_front();

            /// @todo Use the discovery_iterator to find the characteristic
            /// associated with this gatt_handle_attribute.
//            ble::gatt::service_container::discovery_iterator::iterator_node
//                const node = *this->discovery_iterator;

            /// @todo Add the attribute to the characteristic here:
            (void) attribute;
            /// node.characteristic.attribute_add(attribute);   @todo
#endif
        }
    }
    else if (gatt_error == ble::att::error_code::attribute_not_found)
    {
        // This error indicates that there are no more attributes
        // to be found in the range requested. Set response_end and
        // gatt_handle_attribute to complete service discovery below.
        response_end = true;
        gatt_handle_attribute = ble::att::handle_maximum;
    }
    else
    {
        logger.warn("attribute discovered: 0x%04x: %s: "
                    "error: %u, gatt_handle: 0x%04x",
                    gatt_handle_attribute, uuid_char_buffer,
                    gatt_error, gatt_handle_error);

        this->discovery_complete(gatt_error);
        return;
    }

    if (response_end)
    {
        uint16_t const last_attribute_handle =
            this->discovery_handle_range.second;

        uint16_t const gatt_handle_next = gatt_handle_attribute + 1u;
        if ((gatt_handle_attribute == ble::att::handle_maximum) ||
            (gatt_handle_next > last_attribute_handle))
        {
            // Attribute discovery complete. This concludes attribute discovery.
            logger.debug("attribute discovery complete");
            this->discovery_complete(ble::att::error_code::success);
        }
        else
        {
            // Continue the discovery of attributes.
            std::errc const error =
                this->service_discovery.discover_attributes(
                    connection_handle,
                    gatt_handle_next,
                    last_attribute_handle);

            if (not is_success(error))
            {
                logger.error("service_builder::discover_attributes: "
                             "h: [0x%04x, 0x%04x]: failed: %u",
                             gatt_handle_next,
                             last_attribute_handle,
                             error);
                this->discovery_complete(ble::att::error_code::unknown);
            }
        }
    }
}

void service_builder::discovery_failed(
    uint16_t                    connection_handle,
    ble::att::error_code        gatt_error)
{
    if (not this->is_discovering(connection_handle))
    {
        return;
    }

    logger::instance().warn("service_builder: discovery failed: c: 0x%04x, "
                            "error: %u", connection_handle, gatt_error);

    this->discovery_complete((gatt_error == ble::att::error_code::success)
                             ? ble::att::error_code::unknown : gatt_error);
}

void service_builder::release_services()
{
    if (this->service_container)
    {
        while (not this->service_container->empty())
        {
            ble::gatt::service& service = this->service_container->front();
            this->service_container->pop_front();

            while (not service.characteristic_list.empty())
            {
                ble::gatt::characteristic& characteristic =
                    static_cast<ble::gatt::characteristic&>(
                        service.characteristic_list.front());
                service.characteristic_list.pop_front();

                while (not characteristic.descriptor_list.empty())
                {
                    ble::gatt::descriptor_base& descriptor =
                        static_cast<ble::gatt::descriptor_base&>(
                            characteristic.descriptor_list.front());
                    characteristic.descriptor_list.pop_front();
                    descriptor.decl.handle         = ble::att::handle_invalid;
                    descriptor.decl.attribute_type =
                        ble::gatt::attribute_type::undefined;
                    descriptor.decl.properties     = ble::gatt::properties();
                    descriptor.characteristic_ptr  = nullptr;
                    this->free_list.descriptors.push_back(descriptor);
                }

                characteristic.value_handle    = ble::att::handle_invalid;
                characteristic.decl.handle     = ble::att::handle_invalid;
                characteristic.decl.properties = ble::gatt::properties();
                this->free_list.characteristics.push_back(characteristic);
            }

            service.decl.handle = ble::att::handle_invalid;
            service.end_handle  = ble::att::handle_invalid;
            this->free_list.services.push_back(service);
        }
    }

    this->service_container             = nullptr;
    this->discovery_connection          = ble::gap::handle_invalid;
    this->discovery_handle_range.first  = ble::att::handle_invalid;
    this->discovery_handle_range.second = ble::att::handle_invalid;
    this->discovery_iterator            =
        ble::gatt::service_container::discovery_iterator();
    this->descriptor_handle_range.first  = ble::att::handle_invalid;
    this->descriptor_handle_range.second = ble::att::handle_invalid;
    this->completion_notification       = nullptr;
    this->discovery_in_progress         = false;
}

void service_builder::descriptors_discover_next(
    uint16_t                                            connection_handle,
    ble::gatt::service_container::discovery_iterator    iter)
{
    logger& logger = logger::instance();

    ble::gatt::service_container::discovery_iterator const iter_end =
        this->service_container->discovery_end();

    for (; iter != iter_end; ++iter)
    {
        ble::att::handle_range const chr_range = iter.handle_range();
        ble::gatt::characteristic const& characteristic = iter->characteristic;

        // Descriptors follow the characteristic value handle. Requesting from
        // the declaration handle would return the declaration and value
        // attributes as if they were descriptors.
        bool const has_room =
            (characteristic.value_handle >= chr_range.first) &&
            (characteristic.value_handle <  chr_range.second);

        if (has_room)
        {
            this->discovery_iterator = iter;
            this->descriptor_handle_range.first  = characteristic.value_handle + 1u;
            this->descriptor_handle_range.second = chr_range.second;

            std::errc const error =
                this->service_discovery.discover_descriptors(
                    connection_handle,
                    this->descriptor_handle_range.first,
                    this->descriptor_handle_range.second);

            if (not is_success(error))
            {
                logger.error("service_builder::discover_descriptors: "
                             "h: [0x%04x, 0x%04x]: failed: %u",
                             this->descriptor_handle_range.first,
                             this->descriptor_handle_range.second, error);
                this->discovery_complete(ble::att::error_code::unknown);
            }
            return;
        }
    }

    // No characteristic remains with room for descriptors.
    logger.debug("descriptor discovery complete");
    this->discovery_iterator = iter_end;
    this->discovery_complete(ble::att::error_code::success);
}

void service_builder::discovery_complete(ble::att::error_code error)
{
    this->discovery_in_progress = false;

    if (error == ble::att::error_code::success)
    {
        this->trim_discovery_handle_range();
        logger::instance().debug(
            "service discovery handle range: h: [0x%04x, 0x%04x]",
            this->discovery_handle_range.first,
            this->discovery_handle_range.second);
    }

    if (this->completion_notification)
    {
        completion_notify *completion = this->completion_notification;
        this->completion_notification = nullptr;
        completion->notify(error);
    }
}

void service_builder::trim_discovery_handle_range()
{
    // The last handle in use is the highest service declaration handle or
    // characteristic last handle (value handle or last descriptor handle).
    // The container is not required to be sorted; if it holds no attributes
    // the discovery range is left unchanged.
    uint16_t handle_last = ble::att::handle_invalid;
    for (ble::gatt::service const& service : *this->service_container)
    {
        handle_last = std::max(handle_last, service.decl.handle);
        for (ble::gatt::attribute const& attr : service.characteristic_list)
        {
            ble::gatt::characteristic const& characteristic =
                static_cast<ble::gatt::characteristic const&>(attr);
            handle_last = std::max(handle_last,
                                   characteristic.handle_range().second);
        }
    }

    if (handle_last != ble::att::handle_invalid)
    {
        this->discovery_handle_range.second = handle_last;
    }
}

} // namespace gattc
} // namespace ble
