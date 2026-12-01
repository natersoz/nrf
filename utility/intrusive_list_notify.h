/**
 * @file intrusive_list_notify.h
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

/**
 * Call notify(node) for each node of a boost::intrusive::list, in order, until
 * it returns false.
 *
 * The nodes may be linked to, or unlinked from, the list by the notify function:
 * the node being notified, the next node, or any other.
 * A node which is unlinked prior to its turn is not notified.
 * A node which is linked during notification is not notified until the next call.
 *
 * Nodes which are yet to be notified are held by a second list so that no
 * iterator is held across the call to notify(). This requires that nodes unlink
 * themselves without reference to their list; i.e. link_mode<auto_unlink> and
 * constant_time_size<false>.
 *
 * @note This is not reentrant: notify() must not call this function for the
 * same list.
 */
template <typename list_type, typename notify_func_type>
void intrusive_list_notify(list_type& list, notify_func_type&& notify)
{
    list_type pending;
    pending.splice(pending.end(), list);

    while (not pending.empty())
    {
        auto& node = pending.front();
        list.splice(list.end(), pending, pending.begin());

        if (not notify(node))
        {
            break;
        }
    }

    // If notification ended early then restore the remaining nodes.
    list.splice(list.end(), pending);
}
