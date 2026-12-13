/**
 * @file ble/gatt_service_container.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "gatt_service_container.h"
#include "project_assert.h"

#include <algorithm>
#include <cstring>
#include <utility>

namespace ble
{
namespace gatt
{

ble::gatt::service const*
    service_container::find_service(ble::att::uuid const &uuid) const
{
    service_list_type::const_iterator iter =
        std::find_if(this->begin(), this->end(),
                     [&uuid] (ble::gatt::service const& service_in_list) {
                         return uuid == service_in_list.uuid; });

    return (iter == this->end())? nullptr : &*iter;
}

ble::gatt::service*
    service_container::find_service(ble::att::uuid const &uuid)
{
    return const_cast<ble::gatt::service*>(
        std::as_const(*this).find_service(uuid)
        );
}

ble::gatt::service const*
    service_container::find_service(ble::gatt::service_type uuid_16) const
{
    return this->find_service(ble::att::uuid(uuid_16));
}

ble::gatt::service* service_container::find_service(ble::gatt::service_type uuid_16)
{
    return const_cast<ble::gatt::service*>(std::as_const(*this).find_service(uuid_16));
}

/**
 * Find the service which contains the attribute handle: the service with the
 * highest declaration handle which is <= handle. The container is not required
 * to be sorted by handle. Services whose handles are unassigned
 * (ble::att::handle_invalid) are ignored.
 *
 * If that service's end handle is known and the handle lies beyond it then
 * the handle belongs to no service in the container (e.g. a service which
 * was not added) and nullptr is returned.
 */
ble::gatt::service const*
    service_container::find_service_by_handle(uint16_t handle) const
{
    ble::gatt::service const* service_assoc = nullptr;
    for (ble::gatt::service const& service : *this)
    {
        uint16_t const service_handle = service.decl.handle;
        if ((service_handle != ble::att::handle_invalid) and
            (service_handle <= handle) and
            ((service_assoc == nullptr) or
             (service_assoc->decl.handle < service_handle)))
        {
            service_assoc = &service;
        }
    }

    if (service_assoc and
        (service_assoc->end_handle != ble::att::handle_invalid) and
        (handle > service_assoc->end_handle))
    {
        return nullptr;
    }

    return service_assoc;
}

ble::gatt::service* service_container::find_service_by_handle(uint16_t handle)
{
    return const_cast<ble::gatt::service*>(
        std::as_const(*this).find_service_by_handle(handle));
}

/**
 * When the service end handle is known it ends the range.
 * Otherwise the service handle range ends one before the next service
 * declaration handle; i.e. the smallest assigned service handle greater than
 * this service's handle. The container is not required to be sorted by handle.
 * Services with unassigned handles (ble::att::handle_invalid) are ignored.
 * If there is no following service the range ends at handle_maximum.
 */
ble::att::handle_range service_container::service_handle_range(
    ble::gatt::service const& service) const
{
    uint16_t const handle_first = service.decl.handle;

    if ((service.end_handle != ble::att::handle_invalid) and
        (service.end_handle >= handle_first))
    {
        return ble::att::handle_range(handle_first, service.end_handle);
    }

    uint16_t handle_next = ble::att::handle_invalid;

    for (ble::gatt::service const& other : *this)
    {
        uint16_t const other_handle = other.decl.handle;
        if ((other_handle != ble::att::handle_invalid) and
            (other_handle > handle_first) and
            ((handle_next == ble::att::handle_invalid) or
             (other_handle < handle_next)))
        {
            handle_next = other_handle;
        }
    }

    // handle_next > handle_first >= 0, so handle_next - 1 cannot wrap.
    uint16_t const handle_last = (handle_next == ble::att::handle_invalid)
                                 ? ble::att::handle_maximum
                                 : static_cast<uint16_t>(handle_next - 1u);

    return ble::att::handle_range(handle_first, handle_last);
}

ble::gatt::attribute const*
    service_container::find_attribute(uint16_t handle) const
{
    for (ble::gatt::service const& service : *this)
    {
        ble::gatt::attribute const* attribute = service.find_attribute(handle);
        if (attribute)
        {
            return attribute;
        }
    }

    return nullptr;
}

ble::gatt::attribute* service_container::find_attribute(uint16_t handle)
{
    return const_cast<ble::gatt::attribute*>(
        std::as_const(*this).find_attribute(handle)
        );
}

ble::gatt::characteristic const*
    service_container::find_characteristic(uint16_t handle) const
{
    // Unassigned characteristic handles are handle_invalid; never match them.
    if (handle == ble::att::handle_invalid)
    {
        return nullptr;
    }

    for (ble::gatt::service const& service : *this)
    {
        for (ble::gatt::attribute const& attr : service.characteristic_list)
        {
            characteristic const& chr =
                static_cast<characteristic const&>(attr);
            if ((chr.decl.handle == handle) or (chr.value_handle == handle))
            {
                return &chr;
            }
        }
    }

    return nullptr;
}

ble::gatt::characteristic*
    service_container::find_characteristic(uint16_t handle)
{
    return const_cast<ble::gatt::characteristic*>(
        std::as_const(*this).find_characteristic(handle)
        );
}

ble::gatt::characteristic const*
    service_container::find_characteristic(ble::att::uuid const &uuid) const
{
    for (ble::gatt::service const& service : *this)
    {
        ble::gatt::characteristic const* characteristic =
            service.find_characteristic(uuid);
        if (characteristic)
        {
            return characteristic;
        }
    }

    return nullptr;
}

ble::gatt::characteristic*
    service_container::find_characteristic(ble::att::uuid const &uuid)
{
    return const_cast<ble::gatt::characteristic*>(
        std::as_const(*this).find_characteristic(uuid)
        );
}

ble::gatt::characteristic const* service_container::find_characteristic(
    ble::gatt::characteristic_type const uuid_16) const
{
    return this->find_characteristic(ble::att::uuid(uuid_16));
}

ble::gatt::characteristic* service_container::find_characteristic(
    ble::gatt::characteristic_type const uuid_16)
{
    return const_cast<ble::gatt::characteristic*>(
        std::as_const(*this).find_characteristic(uuid_16)
        );
}

void service_container::cccd_set(ble::gatt::attribute&    cccd,
                                 uint16_t                 configuration_bits)
{
    ble::gatt::attribute const& cccd_const = cccd;
    void const* const           data       = cccd_const.data_pointer();

    uint16_t current_bits = 0u;
    if ((data == nullptr) or (cccd_const.data_length() != sizeof(current_bits)))
    {
        return;
    }

    memcpy(&current_bits, data, sizeof(current_bits));
    if (current_bits != configuration_bits)
    {
        cccd.write(ble::att::op_code::write_request,
                   0u, sizeof(configuration_bits), &configuration_bits);
    }
}

void service_container::cccd_reset()
{
    this->cccd_for_each([](ble::gatt::attribute& cccd) { cccd_set(cccd, 0u); });
}

/**
 * Point the iterator to the first characteristic of the first service in the
 * list which contains characteristics. If no service contains characteristics
 * then the result equals discovery_end().
 *
 * @return ble::gatt::service_container::discovery_iterator
 */
ble::gatt::service_container::discovery_iterator
    service_container::discovery_begin()
{
    ble::gatt::service_container::iterator serv_iterator = this->begin();

    // Skip leading services which contain no characteristics, matching the
    // behavior of discovery_iterator::increment().
    while ((serv_iterator != this->end()) and
           serv_iterator->characteristic_list.empty())
    {
        ++serv_iterator;
    }

    attribute::list_type::iterator
        char_iterator(this->characteristic_sentinel.end());
    if (serv_iterator != this->end())
    {
        ble::gatt::service &service = *serv_iterator;
        char_iterator = service.characteristic_list.begin();
    }

    return discovery_iterator(this, serv_iterator, char_iterator);
}

// Point the iterator to the end characteristic of the last service in the
// list. This works even if there is no characteristic in the last service.
ble::gatt::service_container::discovery_iterator
    service_container::discovery_end()
{
    ble::gatt::service_container::iterator serv_iterator = this->end();
    attribute::list_type::iterator
        char_iterator(this->characteristic_sentinel.end());
    return discovery_iterator(this, serv_iterator, char_iterator);
}

ble::gatt::service_container::discovery_iterator
    service_container::next_open_characteristic(discovery_iterator disco_iter)
{
    logger &logger = logger::instance();

    ble::gatt::service_container::discovery_iterator iter_end =
        this->discovery_end();
    for (; disco_iter != iter_end; ++disco_iter)
    {
        ble::att::handle_range const handle_range = disco_iter.handle_range();

        // Each characteristic requires 2 handles: a declaration handle
        // and its value handle. If there is room for other attributes prior
        // to the next characteristic handle then it is considered 'open'.
        if (handle_range.second >= handle_range.first + 2u)
        {
            logger.debug("------ open_characteristic found:");
            disco_iter.print(logger::level::debug);
            break;
        }
    }

    return disco_iter;
}

} // namespace gatt
} // namespace ble
