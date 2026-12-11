/**
 * @file nordic_ble_gap_logger.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * GAP address logging for the Nordic softdevice types.
 */

#include "ble/nordic_ble_gap_logger.h"
#include "ble/gap_address.h"

#include <iterator>

namespace nordic
{

char const* ble_gap_addr_type_string(uint8_t addr_type)
{
    switch (addr_type)
    {
    case BLE_GAP_ADDR_TYPE_PUBLIC:
        return "public";
    case BLE_GAP_ADDR_TYPE_RANDOM_STATIC:
        return "random static";
    case BLE_GAP_ADDR_TYPE_RANDOM_PRIVATE_RESOLVABLE:
        return "random resolvable";
    case BLE_GAP_ADDR_TYPE_RANDOM_PRIVATE_NON_RESOLVABLE:
        return "random non-resolvable";
    case BLE_GAP_ADDR_TYPE_ANONYMOUS:
        return "anonymous";
    default:
        return "invalid";
    }
}

void log_address(logger::level          log_level,
                 char const*            prefix,
                 ble_gap_addr_t const&  addr)
{
    ble::gap::address const address(addr.addr, addr.addr_type);
    char address_buffer[ble::gap::address::chars_length];
    address.to_chars(std::begin(address_buffer), std::end(address_buffer));

    logger::instance().write(
        log_level, "%s%s, peer_id: %u, type: %u '%s'",
        prefix, address_buffer, addr.addr_id_peer, addr.addr_type,
        ble_gap_addr_type_string(addr.addr_type));
}

} // namespace nordic
