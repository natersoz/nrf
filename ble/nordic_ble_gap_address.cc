/**
 * @file ble/nordic_ble_gap_address.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/nordic_ble_gap_address.h"
#include <algorithm>
#include <iterator>

namespace nordic
{

ble_gap_address::ble_gap_address(ble::gap::address const& address)
{
    static_assert(ble::gap::address::octet_length == sizeof(this->addr));

    this->addr_id_peer  = 0u;
    this->addr_type     = address_type(address.type);
    std::copy(std::begin(address.octets), std::end(address.octets), this->addr);
}

} // namespace nordic
