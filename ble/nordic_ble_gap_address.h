/**
 * @file ble/nordic_ble_gap_address.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/gap_address.h"
#include <ble_gap.h>

#include <cstdint>

namespace nordic
{

/**
 * @struct ble_gap_address
 * A class which allows for easy conversion from ble::gap::address to
 * Nordic typedef struct ble_gap_addr_t BLE address representation.
 */
struct ble_gap_address: public ble_gap_addr_t
{
    /// Convert a generic ble::gap::address::type to a Nordic address type.
    static constexpr uint8_t address_type(enum ble::gap::address::type addr_type)
    {
        switch (addr_type)
        {
        case ble::gap::address::type::public_device:
            return BLE_GAP_ADDR_TYPE_PUBLIC;
        case ble::gap::address::type::random_static:
            return BLE_GAP_ADDR_TYPE_RANDOM_STATIC;
        case ble::gap::address::type::random_private_resolvable:
            return BLE_GAP_ADDR_TYPE_RANDOM_PRIVATE_RESOLVABLE;
        case ble::gap::address::type::random_private_non_resolvable:
            return BLE_GAP_ADDR_TYPE_RANDOM_PRIVATE_NON_RESOLVABLE;
        case ble::gap::address::type::anonymous:
            return BLE_GAP_ADDR_TYPE_ANONYMOUS;
        default:
            // A value which is not one of the address types.
            return BLE_GAP_ADDR_TYPE_ANONYMOUS;
        }
    }

    ~ble_gap_address()                                  = default;

    ble_gap_address(ble_gap_address const&)             = default;
    ble_gap_address(ble_gap_address &&)                 = default;
    ble_gap_address& operator=(ble_gap_address const&)  = default;
    ble_gap_address& operator=(ble_gap_address&&)       = default;

    /** Create Nordic address from a generic ble::gap::address. */
    ble_gap_address(ble::gap::address const& address);
};

static_assert(ble_gap_address::address_type(ble::gap::address::type::anonymous) ==
              BLE_GAP_ADDR_TYPE_ANONYMOUS);

} // namespace nordic
