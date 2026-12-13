/**
 * @file ble/service/gatt_service.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Provide the Generic Attribute (GATT) service 0x1801.
 * @see https://www.bluetooth.com/specifications/gatt
 */

#pragma once

#include "ble/gatt_service.h"
#include "ble/gatt_descriptors.h"
#include "ble/gatt_enum_types.h"

namespace ble
{
namespace service
{

/**
 * @class service_changed
 * The Service Changed characteristic 0x2A05: the range of handles whose
 * services have changed, indicated to clients which enable it in the CCCD.
 *
 * @note With the Nordic softdevice the softdevice owns the GATT service, this
 * characteristic and its value; see nordic::ble_stack::init(). The handles of
 * this object are set to those of the softdevice's attributes so that writes
 * to the CCCD are found. A change is indicated with
 * sd_ble_gatts_service_changed().
 */
class service_changed: public gatt::characteristic
{
public:
    virtual ~service_changed() override                 = default;

    service_changed(service_changed const&)             = delete;
    service_changed(service_changed &&)                 = delete;
    service_changed& operator=(service_changed const&)  = delete;
    service_changed& operator=(service_changed&&)       = delete;

    service_changed() :
        gatt::characteristic(gatt::characteristic_type::service_changed,
                             gatt::properties::indicate),
        cccd(*this)
    {
        this->descriptor_add(this->cccd);
    }

    ble::gatt::client_characteristic_configuration_descriptor cccd;
};

/**
 * @class gatt_service
 * The Generic Attribute (GATT) service 0x1801 with its Service Changed
 * characteristic.
 */
class gatt_service: public gatt::service
{
public:
    virtual ~gatt_service() override             = default;

    gatt_service(gatt_service const&)             = delete;
    gatt_service(gatt_service &&)                 = delete;
    gatt_service& operator=(gatt_service const&)  = delete;
    gatt_service& operator=(gatt_service&&)       = delete;

    /// Construct a Generic Attribute (GATT) Service as a primary service.
    gatt_service():
        service(gatt::service_type::generic_attribute,
                gatt::attribute_type::primary_service)
    {
        this->characteristic_add(this->service_changed_characteristic);
    }

    service_changed service_changed_characteristic;
};

} // namespace service
} // namespace ble
