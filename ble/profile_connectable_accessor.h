/**
 * @file ble/profile_connectable_accessor.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * A link from the parts of a BLE connectable to the connectable which owns
 * them.
 */

#pragma once

namespace ble
{
namespace profile
{

struct connectable;

/**
 * @class connectable_accessor
 * The parts of a ble::profile::connectable inherit this class to carry a
 * link to the connectable which owns them:
 * - ble::gap::connection
 * - ble::gatts::event_observer
 * - ble::gatts::operations
 * - ble::gattc::event_observer
 * - ble::gattc::operations
 * The connectable constructor sets the link; until then get_connectable()
 * returns nullptr.
 */
class connectable_accessor
{
public:
    virtual ~connectable_accessor()                              = default;

    connectable_accessor(connectable_accessor const&)            = delete;
    connectable_accessor(connectable_accessor &&)                = delete;
    connectable_accessor& operator=(connectable_accessor const&) = delete;
    connectable_accessor& operator=(connectable_accessor&&)      = delete;

    connectable_accessor(): connectable_(nullptr) {}

    ble::profile::connectable const *get_connectable() const {
        return this->connectable_;
    }

    ble::profile::connectable *get_connectable() {
        return this->connectable_;
    }

    void set_connectable(ble::profile::connectable *connectable) {
        this->connectable_ = connectable;
    }

private:
    ble::profile::connectable *connectable_;
};

} // namespace profile
} // namespace ble
