/**
 * @file ble/gap_event_observable.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * A list of ble::gap::event_observer objects which receive GAP events in
 * addition to the ble::profile::connectable GAP connection.
 * Used for observers such as ble::gap::event_logger.
 */

#pragma once

#include "ble/gap_event_observer.h"

#include <boost/intrusive/list.hpp>

namespace ble
{
namespace gap
{

class event_observable
{
public:
    ~event_observable()                                   = default;

    event_observable()                                    = default;
    event_observable(event_observable const&)             = delete;
    event_observable(event_observable &&)                 = delete;
    event_observable& operator=(event_observable const&)  = delete;
    event_observable& operator=(event_observable&&)       = delete;

    /// @return true if the observer was attached; false if already attached.
    bool attach(event_observer& observer)
    {
        if (observer.hook.is_linked()) { return false; }
        this->observer_list.push_back(observer);
        return true;
    }

    /// @return true if the observer was attached; false if already attached.
    bool attach_first(event_observer& observer)
    {
        if (observer.hook.is_linked()) { return false; }
        this->observer_list.push_front(observer);
        return true;
    }

    /// @return true if the observer was detached; false if not attached.
    bool detach(event_observer& observer)
    {
        if (not observer.hook.is_linked()) { return false; }
        observer.hook.unlink();
        return true;
    }

    /**
     * Call @p notify_func(event_observer&) for each attached observer.
     * The iterator is advanced before the call so that an observer may
     * detach itself from within the callback.
     */
    template <typename notify_func_type>
    void for_each(notify_func_type&& notify_func)
    {
        for (auto iter  = this->observer_list.begin();
                  iter != this->observer_list.end(); )
        {
            event_observer& observer = *iter;
            ++iter;
            notify_func(observer);
        }
    }

private:
    using list_type = boost::intrusive::list<
        event_observer,
        boost::intrusive::constant_time_size<false>,
        boost::intrusive::member_hook<
            event_observer,
            event_observer::list_hook_type,
            &event_observer::hook>
    >;

    list_type observer_list;
};

} // namespace gap
} // namespace ble
