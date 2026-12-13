/**
 * @file ble/gatt_characteristic.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/gatt_attribute.h"
#include "ble/gatt_descriptors.h"
#include "ble/gatt_enum_types.h"
#include "project_assert.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace ble
{
namespace gatt
{

class service;

/**
 * @struct characteristic
 * A container of the Bluetooth LE characteristic:
 * - Inherits from ble::gatt::attribute, so it contains the declaration:
 *   properties and declaration handle.
 * - The uuid:         which may be 16 or 128-bit.
 * - The value handle: when accessed points to the attribute data accessors.
 *   The value handle is associated with the member uuid, not the declaration.
 * - A descriptor list: Which contains a list of BLE descriptors (if any).
 * - A pointer to the containing service.
 */
struct characteristic: public attribute
{
    virtual ~characteristic() override                  = default;

    characteristic(characteristic const&)               = delete;
    characteristic(characteristic &&)                   = delete;
    characteristic& operator=(characteristic const&)    = delete;
    characteristic& operator=(characteristic&&)         = delete;

    /** A characteristic which is uninitialized. The uuid is zero filled */
    characteristic() :
        attribute(attribute_type::characteristic, 0u),
        uuid(),
        value_handle(ble::att::handle_invalid),
        service_(nullptr)
    {
    }

    /** A characteristic created by standard uuid. */
    characteristic(att::uuid const& att_uuid, uint16_t prop_bits) :
        attribute(attribute_type::characteristic, prop_bits),
        uuid(att_uuid),
        value_handle(ble::att::handle_invalid),
        service_(nullptr)
    {
    }

    /** A characteristic created by a 16-bit or 32-bit value. */
    characteristic(uint32_t uuid_32, uint16_t prop_bits) :
        attribute(attribute_type::characteristic, prop_bits),
        uuid(uuid_32),
        value_handle(ble::att::handle_invalid),
        service_(nullptr)
    {
    }

    /** A standard Bluetooth SIG characteristic. */
    characteristic(characteristic_type uuid_ble_sig, uint16_t prop_bits) :
        attribute(attribute_type::characteristic, prop_bits),
        uuid(uuid_ble_sig),
        value_handle(ble::att::handle_invalid),
        service_(nullptr)
    {
    }

    /** @return The service which contains the characteristic. */
    ble::gatt::service const* service() const { return this->service_; }
    ble::gatt::service*       service()       { return this->service_; }

    void descriptor_add(descriptor_base &descriptor) {
        // A descriptor belongs to one characteristic; pushing a linked hook
        // into a second list corrupts both lists.
        ASSERT(not descriptor.hook.is_linked());
        this->descriptor_list.push_back(descriptor);
    }

    /**
     * Get the attribute contained within the characteristic based on the
     * attribute handle.
     *
     * @note The declaration handle is not searched: the Nordic SoftDevice
     *       serves the characteristic declaration itself.
     *
     * @param handle The attribute handle of interest.
     *
     * @return attribute const* The attribute associated with the handle;
     *                          The characteristic value handle included.
     *                          nullptr if not found, or if handle is
     *                          att::handle_invalid: unassigned handles are 0.
     */
    attribute const* find_attribute(uint16_t handle) const
    {
        if (handle == ble::att::handle_invalid)
        {
            return nullptr;
        }

        if (this->value_handle == handle)
        {
            return this;
        }

        for (attribute const &descriptor : this->descriptor_list)
        {
            if (descriptor.decl.handle == handle)
            {
                return &descriptor;
            }
        }

        return nullptr;
    }

    attribute* find_attribute(uint16_t handle)
    {
        return const_cast<ble::gatt::attribute*>(
            std::as_const(*this).find_attribute(handle)
            );
    }

    /**
     * @return The handles of the characteristic: from the declaration handle
     * to the highest of the value and descriptor handles. The descriptors
     * need not be listed in handle order; unassigned (0) handles do not
     * lower the end.
     */
    ble::att::handle_range handle_range() const
    {
        uint16_t handle_last = this->value_handle;
        for (attribute const &descriptor : this->descriptor_list)
        {
            handle_last = std::max(handle_last, descriptor.decl.handle);
        }
        return ble::att::handle_range(this->decl.handle, handle_last);
    }

    att::uuid uuid;
    uint16_t  value_handle;
    list_type descriptor_list;

private:
    /**
     * When adding a characteristic to a service allow the service to set
     * itself as the service which contains the characteristic.
     */
    ble::gatt::service* service_;
    friend class ble::gatt::service;
};

} // namespace gatt
} // namespace ble
