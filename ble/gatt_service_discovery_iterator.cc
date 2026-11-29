/**
 * @file ble/gatt_service_discovery_iterator.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "gatt_service_container.h"
#include "logger.h"
#include "project_assert.h"

#include <iterator>

namespace ble
{
namespace gatt
{

void service_container::discovery_iterator::print(logger::level level) const
{
    logger &logger = logger::instance();
    iterator_node const node = **this;

    char uuid_char_buffer[ble::att::uuid::conversion_length];

    node.service.uuid.to_chars(std::begin(uuid_char_buffer),
                               std::end(uuid_char_buffer));
    logger.write(level, "service:        (t:0x%04x, h:0x%04x): %s",
                 node.service.decl.attribute_type,
                 node.service.decl.handle, uuid_char_buffer);

    node.characteristic.uuid.to_chars(std::begin(uuid_char_buffer),
                                      std::end(uuid_char_buffer));
    logger.write(level, "characteristic: (t:0x%04x, h:0x%04x): %s",
                 node.characteristic.decl.attribute_type,
                 node.characteristic.decl.handle, uuid_char_buffer);

    ble::att::handle_range const handle_range = this->handle_range();
    logger.write(level, "handle range:   [0x%04x, 0x%04x]",
                 handle_range.first, handle_range.second);
}

void service_container::discovery_iterator::increment()
{
    if (this->service_iterator == this->service_container->end())
    {
        ASSERT(0);      // Programming error: increment past end.
        return;
    }

    ble::gatt::service& service = *this->service_iterator;
    ++this->characteristic_iterator;
    if (this->characteristic_iterator == service.characteristic_list.end())
    {
        ++this->service_iterator;
        if (this->service_iterator == this->service_container->end())
        {
            // The end of the service list; set the characteristic iterator
            // to point at the sentinel.
            this->characteristic_iterator =
                this->service_container->discovery_end().characteristic_iterator;
        }
        else
        {
            ble::gatt::service& service_2 = *this->service_iterator;
            this->characteristic_iterator = service_2.characteristic_list.begin();

            if (this->characteristic_iterator == service_2.characteristic_list.end())
            {
                // This service contains no characteristics; skip to the next.
                // Note: This is a recursive call.
                this->increment();
            }
        }
    }
}

void service_container::discovery_iterator::decrement()
{
    bool const at_service_start =
        (this->service_iterator == this->service_container->end()) ||
        (this->characteristic_iterator ==
         this->service_iterator->characteristic_list.begin());

    if (at_service_start)
    {
        // Move to the previous service which contains characteristics,
        // skipping empty services; the reverse of increment().
        ble::gatt::service_container::iterator srv_iter = this->service_iterator;
        do
        {
            if (srv_iter == this->service_container->begin())
            {
                // Programming error: decrement past begin.
                // Leave the iterator unmodified.
                ASSERT(0);
                return;
            }
            --srv_iter;
        }
        while (srv_iter->characteristic_list.empty());

        this->service_iterator        = srv_iter;
        this->characteristic_iterator = srv_iter->characteristic_list.end();
    }

    --this->characteristic_iterator;
}

/**
 * Get the characteristic handle range from the iterator.
 * The handle range [first, second] is the characteristic declaration handle
 * (the lowest valued handle within the characteristic) to the next
 * characteristic declaration handle within the same service, -1.
 * For the last characteristic of a service the range ends at the end of the
 * service; @see service_container::service_handle_range().
 * The last handle may be the characteristic value handle if the
 * characteristic has no descriptors, or the last descriptor handle.
 *
 * @return ble::att::handle_range The handle range associated with
 *                                the current characteristic.
 */
ble::att::handle_range service_container::discovery_iterator::handle_range() const
{
    if (this->service_iterator == this->service_container->end())
    {
        /// @todo check logic:
        return ble::att::handle_range(ble::att::handle_maximum,
                                      ble::att::handle_maximum);
    }
    else
    {
        // The range ends just before the next characteristic within the same
        // service. The last characteristic of a service ends where its service
        // ends; it must not extend into the next service's declaration nor
        // dereference the end-of-container sentinel.
        ble::gatt::service const& service = *this->service_iterator;
        ble::gatt::attribute::list_type::iterator chr_next =
            std::next(this->characteristic_iterator);

        uint16_t const handle_last =
            (chr_next == service.characteristic_list.end())
            ? this->service_container->service_handle_range(service).second
            : static_cast<uint16_t>(chr_next->decl.handle - 1u);

        ble::att::handle_range const handle_range(
            this->characteristic_iterator->decl.handle, handle_last);

        return handle_range;
    }
}

} // namespace gatt
} // namespace ble
