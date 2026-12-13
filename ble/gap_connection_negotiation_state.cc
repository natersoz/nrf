/**
 * @file ble/gap_connection_negotiation_state.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * ble::gap::connection::negotiation_state implementation.
 */

#include "ble/gap_connection.h"
#include "logger.h"

namespace ble
{
namespace gap
{

connection::negotiation_state::negotiation_state() :
    gatt_mtu_exchange_pending_(false),
    gap_connection_parameters_update_pending_(false),
    link_layer_update_pending_(false),
    phy_layer_update_pending_(false),
    completion_notification_(nullptr)
{
}

bool connection::negotiation_state::is_any_update_pending() const
{
    return
        this->gatt_mtu_exchange_pending_                or
        this->gap_connection_parameters_update_pending_ or
        this->link_layer_update_pending_                or
        this->phy_layer_update_pending_                 ;
}

void connection::negotiation_state::clear_all_pending()
{
    // Cleared on connect and disconnect: stop the timer without notifying.
    this->timer_stop();
    this->gatt_mtu_exchange_pending_                = false;
    this->gap_connection_parameters_update_pending_ = false;
    this->link_layer_update_pending_                = false;
    this->phy_layer_update_pending_                 = false;
}

bool connection::negotiation_state::is_gatt_mtu_exchange_pending() const
{
    return this->gatt_mtu_exchange_pending_;
}

bool connection::negotiation_state::is_gap_connection_parameters_pending() const
{
    return this->gap_connection_parameters_update_pending_;
}

bool connection::negotiation_state::is_link_layer_update_pending() const
{
    return this->link_layer_update_pending_;
}

bool connection::negotiation_state::is_phy_layer_update_pending() const
{
    return this->phy_layer_update_pending_;
}

void connection::negotiation_state::set_gatt_mtu_exchange_pending(bool is_pending)
{
    this->set_pending(this->gatt_mtu_exchange_pending_, is_pending, "gatt_mtu_exchange");
}

void connection::negotiation_state::set_gap_connection_parameters_pending(bool is_pending)
{
    this->set_pending(this->gap_connection_parameters_update_pending_, is_pending,
                      "gap_connection_parameters");
}

void connection::negotiation_state::set_link_layer_update_pending(bool is_pending)
{
    this->set_pending(this->link_layer_update_pending_, is_pending, "link_layer_update");
}

void connection::negotiation_state::set_phy_layer_update_pending(bool is_pending)
{
    this->set_pending(this->phy_layer_update_pending_, is_pending, "phy_layer_update");
}

void connection::negotiation_state::set_completion_notification(completion_notify *notify)
{
    this->completion_notification_ = notify;
}

void connection::negotiation_state::set_pending(bool&       pending_flag,
                                                bool        is_pending,
                                                char const* name)
{
    bool const updates_were_pending = this->is_any_update_pending();
    pending_flag = is_pending;
    bool const updates_are_pending  = this->is_any_update_pending();

    logger::instance().debug("set_%s_pending: %u, any pending: %u, callback: %p",
                             name, is_pending, updates_are_pending,
                             static_cast<void const*>(this->completion_notification_));

    if (is_pending)
    {
        this->timer_start();
    }
    else if (updates_were_pending and not updates_are_pending)
    {
        // This change cleared the last pending update: stop the timer and
        // notify the negotiation state observer.
        this->timer_stop();
        if (this->completion_notification_)
        {
            this->completion_notification_->notify(completion_notify::reason::complete);
        }
    }
}

} // namespace gap
} // namespace ble
