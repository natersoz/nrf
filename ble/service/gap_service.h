/**
 * @file ble/service/gap_service.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Provide the Generic Access (GAP) service 0x1800 and its characteristics:
 * Device Name, Appearance and Peripheral Preferred Connection Parameters.
 *
 * @note With the Nordic softdevice the softdevice owns this service.
 * nordic_add_gap_service() passes the values of these characteristics to
 * sd_ble_gap_device_name_set(), sd_ble_gap_appearance_set() and
 * sd_ble_gap_ppcp_set(), which copy them; later changes to these objects
 * are not seen by peers.
 *
 * @see https://www.bluetooth.com/specifications/gatt
 */

#pragma once

#include "ble/gatt_service.h"
#include "ble/gap_types.h"
#include "ble/gatt_enum_types.h"
#include "ble/gatt_appearance.h"

#include <cstddef>
#include <cstdint>

namespace ble
{
namespace service
{

/**
 * @class device_name
 * The Device Name characteristic 0x2A00: a UTF-8 string, not null
 * terminated. The string is not copied and must outlive this object.
 */
class device_name: public gatt::characteristic
{
public:
    virtual ~device_name() override             = default;

    device_name(device_name const&)             = delete;
    device_name(device_name &&)                 = delete;
    device_name& operator=(device_name const&)  = delete;
    device_name& operator=(device_name&&)       = delete;

    device_name() = delete;

    device_name(char const *name, att::length_t name_length):
        gatt::characteristic(gatt::characteristic_type::device_name,
                             gatt::properties::read),
        device_name_(name),
        device_name_length_(name_length)
    {
    }

    virtual void const* data_pointer() const override {
        return this->device_name_;
    }

    virtual att::length_t data_length() const override {
        return this->device_name_length_;
    }

private:
    char const    *const device_name_;
    att::length_t const  device_name_length_;
};

/**
 * @class appearance
 * The Appearance characteristic 0x2A01: a 16-bit value, little endian.
 * @see enum class ble::gatt::appearance
 */
class appearance: public gatt::characteristic
{
public:
    virtual ~appearance() override            = default;

    appearance(appearance const&)             = delete;
    appearance(appearance &&)                 = delete;
    appearance& operator=(appearance const&)  = delete;
    appearance& operator=(appearance&&)       = delete;

    appearance(ble::gatt::appearance device_appearance) :
        gatt::characteristic(gatt::characteristic_type::appearance,
                             gatt::properties::read),
        appearance_(device_appearance)
    {
    }

    virtual void const* data_pointer() const override {
        return &this->appearance_;
    }

    virtual att::length_t data_length() const override {
        return sizeof(this->appearance_);
    }

private:
    ble::gatt::appearance const appearance_;
};

/**
 * @struct ppcp
 * The Peripheral Preferred Connection Parameters characteristic 0x2A04.
 * The value is 4 uint16_t, little endian: the minimum and maximum connection
 * intervals, the slave latency and the supervision timeout; the layout of
 * ble::gap::connection_parameters, which is the value.
 */
struct ppcp: public gatt::characteristic
{
    virtual ~ppcp() override      = default;

    ppcp(ppcp const&)             = delete;
    ppcp(ppcp &&)                 = delete;
    ppcp& operator=(ppcp const&)  = delete;
    ppcp& operator=(ppcp&&)       = delete;

    ppcp(gap::connection_parameters conn_params) :
        gatt::characteristic(gatt::characteristic_type::ppcp, gatt::properties::read),
        connection_parameters(conn_params)
    {
    }

    virtual void const* data_pointer() const override {
        return &this->connection_parameters;
    }

    virtual att::length_t data_length() const override {
        return sizeof(this->connection_parameters);
    }

    ble::gap::connection_parameters const connection_parameters;
};

static_assert(sizeof(ble::gap::connection_parameters) == 4u * sizeof(uint16_t),
              "The PPCP value is the connection_parameters object: 4 uint16_t.");
static_assert((offsetof(ble::gap::connection_parameters, interval_min)        == 0u) and
              (offsetof(ble::gap::connection_parameters, interval_max)        == 2u) and
              (offsetof(ble::gap::connection_parameters, slave_latency)       == 4u) and
              (offsetof(ble::gap::connection_parameters, supervision_timeout) == 6u),
              "The PPCP value fields are in the order the specification requires.");

/**
 * @class gap_service
 * The Generic Access (GAP) service 0x1800.
 * Add the device_name, appearance and ppcp characteristics to it.
 */
class gap_service: public gatt::service
{
public:
    virtual ~gap_service() override             = default;

    gap_service(gap_service const&)             = delete;
    gap_service(gap_service &&)                 = delete;
    gap_service& operator=(gap_service const&)  = delete;
    gap_service& operator=(gap_service&&)       = delete;

    /// Construct a Generic Access (GAP) Service as a primary service.
    gap_service():
        service(gatt::service_type::generic_access,
                gatt::attribute_type::primary_service)
    {
    }
};

} // namespace service
} // namespace ble
