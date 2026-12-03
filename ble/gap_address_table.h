/**
 * @file ble/gap_address_table.h
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/gap_address.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace ble
{
namespace gap
{

/**
 * @class address_table
 * A fixed size table of BLE device addresses, each with the time it was last
 * seen. A scanning central uses it to tell a device it has not yet seen from
 * one it has; e.g. to log an advertising report once per device.
 *
 * Entries are found by address equality, ble::gap::address::operator==;
 * the time is not part of the comparison.
 *
 * When the table is full a new address replaces the entry which was seen
 * least recently: the entry with the greatest age, (now - time).
 * The age is computed with unsigned arithmetic so that it remains correct
 * when the time counter wraps, provided that no entry goes unseen for more
 * than half the range of time_type.
 *
 * @tparam N         The number of address entries the table holds.
 * @tparam time_type An unsigned type for the time; e.g. milliseconds since
 *                   the device started.
 */
template <std::size_t N, typename time_type = uint32_t>
class address_table
{
    static_assert(N > 0u, "the address table must hold at least one entry");
    static_assert(std::is_unsigned<time_type>::value,
                  "time_type must be unsigned for the age to wrap correctly");

public:
    struct entry
    {
        ble::gap::address   address;
        /// The time at which the address was last seen.
        time_type           time;
    };

    ~address_table()                                = default;

    address_table()                                 = default;
    address_table(address_table const&)             = delete;
    address_table(address_table &&)                 = delete;
    address_table& operator=(address_table const&)  = delete;
    address_table& operator=(address_table&&)       = delete;

    /**
     * Record that an address was seen at time now.
     *
     * @param addr The address seen.
     * @param now  The current time.
     *
     * @retval true  The address was not in the table; it has been added.
     *               When the table was full it replaced the entry seen least
     *               recently.
     * @retval false The address was in the table; its time is set to now.
     */
    bool insert(address const& addr, time_type now)
    {
        entry* node = this->find_entry(addr);
        if (node != nullptr)
        {
            node->time = now;
            return false;
        }

        node = (this->count_ < N) ? &this->entries_[this->count_++]
                                  : this->least_recent(now);

        node->address = addr;
        node->time    = now;
        return true;
    }

    /// @return The entry matching the address; nullptr if there is none.
    entry const* find(address const& addr) const
    {
        for (entry const& node : *this)
        {
            if (node.address == addr)
            {
                return &node;
            }
        }
        return nullptr;
    }

    /// Remove all of the entries.
    void clear() { this->count_ = 0u; }

    /// @return The number of entries in the table.
    std::size_t size() const { return this->count_; }

    /// @return The number of entries the table can hold.
    static constexpr std::size_t capacity() { return N; }

    entry const* begin() const { return this->entries_.data(); }
    entry const* end()   const { return this->entries_.data() + this->count_; }

private:
    entry* find_entry(address const& addr)
    {
        return const_cast<entry*>(static_cast<address_table const&>(*this).find(addr));
    }

    /// @return The entry seen least recently. Requires a non-empty table.
    entry* least_recent(time_type now)
    {
        entry* oldest = &this->entries_[0u];
        for (std::size_t index = 1u; index < this->count_; ++index)
        {
            entry& node = this->entries_[index];
            if (static_cast<time_type>(now - node.time) >
                static_cast<time_type>(now - oldest->time))
            {
                oldest = &node;
            }
        }
        return oldest;
    }

    std::array<entry, N>    entries_{};
    std::size_t             count_ = 0u;
};

} // namespace gap
} // namespace ble
