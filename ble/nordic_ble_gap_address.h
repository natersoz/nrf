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

    /**
     * Create Nordic address from a generic ble::gap::address.
     *
     * @note addr_id_peer is 0: the address is used as it is.
     * The SoftDevice sets addr_id_peer in an address which it has resolved to
     * the identity address of a bonded peer; connecting to such a peer by its
     * identity address requires it. ble::gap::address does not carry the
     * flag, so a peer which uses private resolvable addresses is connected
     * to only by the address it advertises with.
     */
    ble_gap_address(ble::gap::address const& address);
};

/*
 * ble::gap::address(uint8_t const*, uint8_t) converts a Nordic address type
 * to ble::gap::address::type by its value: the values must be the same.
 */
static_assert(static_cast<uint8_t>(ble::gap::address::type::public_device) ==
              BLE_GAP_ADDR_TYPE_PUBLIC);
static_assert(static_cast<uint8_t>(ble::gap::address::type::random_static) ==
              BLE_GAP_ADDR_TYPE_RANDOM_STATIC);
static_assert(static_cast<uint8_t>(ble::gap::address::type::random_private_resolvable) ==
              BLE_GAP_ADDR_TYPE_RANDOM_PRIVATE_RESOLVABLE);
static_assert(static_cast<uint8_t>(ble::gap::address::type::random_private_non_resolvable) ==
              BLE_GAP_ADDR_TYPE_RANDOM_PRIVATE_NON_RESOLVABLE);
static_assert(static_cast<uint8_t>(ble::gap::address::type::anonymous) ==
              BLE_GAP_ADDR_TYPE_ANONYMOUS);

} // namespace nordic
