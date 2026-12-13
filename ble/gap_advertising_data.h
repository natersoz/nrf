/**
 * @file ble/gap_advertising_data.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * The advertising and scan response data: formed by the peripheral, and
 * parsed by the central from scan reports.
 */

#pragma once

#include "ble/att.h"
#include "ble/gap_types.h"
#include "project_assert.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>

#include <boost/operators.hpp>

namespace ble
{
namespace gap
{

/**
 * @struct ltv_data
 * Wraps raw ltv data in a read-only accessor.
 * The LTV object is a length octet, a type octet and length - 1 data octets.
 */
struct ltv_data
{
public:
    static constexpr uint8_t offset_length  = 0u;
    static constexpr uint8_t offset_type    = 1u;
    static constexpr uint8_t offset_data    = 2u;

    ~ltv_data()                             = default;

    ltv_data()                              = delete;
    ltv_data(ltv_data const&)               = delete;
    ltv_data(ltv_data &&)                   = delete;
    ltv_data& operator=(ltv_data const&)    = delete;
    ltv_data& operator=(ltv_data&&)         = delete;

    ltv_data(void const *ltv)
    : ltv_pointer(static_cast<uint8_t const*>(ltv))
    {
    }

    /**
     * @return att::length_t The value of the length octet: the length of the
     * type octet and the data octets. It does not include the length octet.
     * The length of the data() is length() - 1.
     */
    att::length_t length() const { return this->ltv_pointer[offset_length]; }

    /**
     * Determine the type the LTV encoded object.
     *
     * @return ble::gap::type The LTV object type.
     */
    ble::gap::type type() const {
        return static_cast<ble::gap::type>(this->ltv_pointer[offset_type]);
    }

    /// @return void const* The pointer to the data portion of the LTV object.
    void const* data() const { return &this->ltv_pointer[offset_data]; }

    uint8_t const* const ltv_pointer;

    /// @{ The octets of the whole LTV object, including the length octet.
    uint8_t const* begin() const { return this->ltv_pointer; }
    uint8_t const* end()   const { return this->ltv_pointer + this->length() + 1u; }
    /// @}
};

/**
 * @see BLUETOOTH SPECIFICATION Version 5.0 | Vol 3, Part C page 2086
 * 11 ADVERTISING AND SCAN RESPONSE DATA FORMAT, Figure 11.1
 */
class advertising_data
{
public:
    /**
     * @class advertising_data::iterator
     * Define a class which can const iterate forward through advertising data.
     * Inherits from less_than_comparable<> to get operators <=, >, >=.
     *
     * Advertising data received from a peer may be malformed. The iterator
     * yields only LTV objects which lie wholly within the data: it becomes
     * end() at an LTV object which does not fit, and at a length of 0, which
     * ends the significant part of the data.
     */
    class iterator : public boost::less_than_comparable<iterator>
    {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type        = ltv_data;
        using difference_type   = std::ptrdiff_t;
        using pointer           = void;
        using reference         = ltv_data;     // Dereferencing returns a value.

        ~iterator()                             = default;
        iterator()                              = default;
        iterator(iterator const&)               = default;
        iterator(iterator &&)                   = default;
        iterator& operator=(iterator const&)    = default;
        iterator& operator=(iterator&&)         = default;

        /**
         * @param ltv     The first LTV object.
         * @param ltv_end One past the end of the advertising data.
         */
        iterator(void const* ltv, void const* ltv_end)
        : ltv_pointer(static_cast<uint8_t const*>(ltv)),
          end_pointer(static_cast<uint8_t const*>(ltv_end))
        {
            this->end_if_not_valid();
        }

        /**
         * Pre-increment operator: ++iterator.
         * Move the iterator to the next instance of LTV data.
         * @return iterator& The iterator after incrementation.
         */
        iterator& operator++()
        {
            if (this->ltv_pointer < this->end_pointer)
            {
                // The length contains the type octet and the data payload
                // octets but not the length octet itself. The object fits,
                // so the next one starts at or before the end.
                this->ltv_pointer += this->ltv_pointer[ltv_data::offset_length] + 1u;
                this->end_if_not_valid();
            }
            return *this;
        }

        /**
         * Post-increment operator: iterator++.
         * Move the iterator to the next instance of LTV data.
         * @return iterator& The iterator before incrementation.
         */
        iterator operator++(int)
        {
            iterator retval = *this;
            ++(*this);
            return retval;
        }

        bool operator==(iterator const& other) const
        {
            return (this->ltv_pointer == other.ltv_pointer);
        }

        bool operator!=(iterator const& other) const
        {
            return not (*this == other);
        }

        bool operator<(iterator const& other) const
        {
            return (this->ltv_pointer < other.ltv_pointer);
        }

        value_type operator*() const { return ltv_data(this->ltv_pointer); }

    private:
        /// Become end() unless an LTV object of length > 0 fits in the data.
        void end_if_not_valid()
        {
            std::ptrdiff_t const remaining = this->end_pointer - this->ltv_pointer;
            if ((remaining < 2) or
                (this->ltv_pointer[ltv_data::offset_length] == 0u) or
                (this->ltv_pointer[ltv_data::offset_length] + 1 > remaining))
            {
                this->ltv_pointer = this->end_pointer;
            }
        }

        uint8_t const* ltv_pointer = nullptr;
        uint8_t const* end_pointer = nullptr;
    };

    static constexpr att::length_t const max_length = 31u;

    using container = std::array<uint8_t, max_length>;

    ~advertising_data()                                     = default;

    advertising_data(advertising_data const&)               = delete;
    advertising_data(advertising_data &&)                   = delete;
    advertising_data& operator=(advertising_data const&)    = delete;
    advertising_data& operator=(advertising_data&&)         = delete;

    /**
     * The default ctor is typically used for creating advertising data within
     * the BLE peripheral role.
     */
    advertising_data(): data_{}, index_(data_.begin())
    {
    }

    /**
     * Supplying a data pointer, length to the ctor is typically used within the
     * BLE central role. The advertising data can be iterated and parsed.
     *
     * @param adv_data The advertising data received from a scan.
     * @param length   The length of the advertising data received from a scan.
     *                 Data beyond max_length is not used.
     */
    advertising_data(void const *adv_data, att::length_t length)
    : data_{}, index_(data_.begin())
    {
        container::value_type const* adv_data_ptr =
            static_cast<container::value_type const*>(adv_data);

        std::size_t const adv_data_length =
            (adv_data_ptr == nullptr) ? 0u
                                      : std::min<std::size_t>(length, this->data_.size());

        this->index_ = std::copy(adv_data_ptr, adv_data_ptr + adv_data_length,
                                 this->data_.begin());
    }

    /** @{
     * In the peripheral role the push_back functions are used to form the
     * advertising data, through the ltv_encode functions.
     * The caller ensures that the data fits; @see ltv_encode_fits().
     */
    void push_back(uint8_t value) {
        ASSERT(this->index_ < this->data_.end());
        *this->index_++ = value;
    }

    void push_back(ltv_data const& ltv) {
        for (uint8_t data : ltv) { this->push_back(data); }
    }
    /// @}

    /** @{
     * The size and capacity functions are used to determine how much space
     * remains available in the advertising data buffer.
     */
    std::size_t size()     const { return this->index_ - this->data_.begin(); }
    std::size_t capacity() const { return this->data_.max_size(); }
    /// @}

    /** @{
     * The advertising_data::iterator allows forward, const iteration within
     * the advertising data typically for parsing the data received from a scan.
     * The dereferenced iterator type is ltv_data.
     */
    iterator begin() const { return iterator(this->data(), this->end_pointer()); }
    iterator end()   const { return iterator(this->end_pointer(), this->end_pointer()); }
    /// @}

    /** @{
     * Obtain the beginning and end pointers to the advertising data.
     */
    uint8_t*       end_pointer()       { return this->index_; }
    uint8_t const* end_pointer() const { return this->index_; }

    uint8_t const* data() const { return this->data_.data(); }
    uint8_t*       data()       { return this->data_.data(); }
    /// @}

private:
    container data_;

    /**
     * Points to 'one past the end' of the advertising data.
     * Keeps track of the advertising data usage.
     */
    container::iterator index_;
};

} // namespace gap
} // namespace ble
