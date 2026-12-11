/**
 * @file ble/gatt_attribute.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/gatt_attribute.h"
#include "logger.h"
#include "project_assert.h"

#include <algorithm>
#include <utility>

namespace ble
{
namespace gatt
{

void* attribute::data_pointer()
{
    return const_cast<void*>(std::as_const(*this).data_pointer());
}

ble::att::length_t attribute::write(ble::att::op_code   write_type,
                                    ble::att::length_t  offset,
                                    ble::att::length_t  length,
                                    void const*         data)
{
    (void) write_type;
    uint8_t* const dst = static_cast<uint8_t*>(this->data_pointer());
    if (dst == nullptr)
    {
        logger::instance().warn("attribute::write(type: 0x%04x, h: 0x%04x): no data",
                                static_cast<unsigned int>(this->decl.attribute_type),
                                this->decl.handle);
        return 0u;
    }

    if (length == 0u)
    {
        return 0u;
    }

    // Limit the copy to the room available beyond the offset.
    ble::att::length_t const length_max = this->data_length_max();
    if (offset >= length_max)
    {
        logger::instance().warn(
            "attribute::write(type: 0x%04x, h: 0x%04x): offset %u >= max %u",
            static_cast<unsigned int>(this->decl.attribute_type),
            this->decl.handle, offset, length_max);
        return 0u;
    }

    ble::att::length_t const copy_length = std::min<ble::att::length_t>(
        length, length_max - offset);

    uint8_t const* const data_in = static_cast<uint8_t const*>(data);
    std::copy(data_in, data_in + copy_length, dst + offset);
    return copy_length;
}

} // namespace gatt
} // namespace ble

