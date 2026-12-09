/**
 * @file nordic_ble_event_observables.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/profile_connectable.h"
#include "ble/gap_event_observable.h"

#include "ble/nordic_ble_event_observer.h"
#include "section_macros.h"
#include "project_assert.h"
#include "logger.h"

#include <nrf_sdh_ble.h>

namespace nordic
{

static ble::profile::connectable::container ble_connectable_container;
static ble::common::event_observer          nordic_common_event_observer;
static ble::gap::event_observable           gap_event_observable;

void register_ble_connectable(ble::profile::connectable& ble_connectable)
{
    if (not ble_connectable_container.attach(ble_connectable))
    {
        logger::instance().warn(
            "register_ble_connectable(0x%p) connectable already registered",
            &ble_connectable);
    }
}

void deregister_ble_connectable(ble::profile::connectable& ble_connectable)
{
    if (not ble_connectable_container.detach(ble_connectable))
    {
        logger::instance().warn(
            "deregister_ble_connectable(0x%p) connectable not registered",
            &ble_connectable);
    }
}

void register_gap_event_observer(ble::gap::event_observer& observer)
{
    if (not gap_event_observable.attach(observer))
    {
        logger::instance().warn(
            "register_gap_event_observer(0x%p) observer already registered",
            &observer);
    }
}

void deregister_gap_event_observer(ble::gap::event_observer& observer)
{
    if (not gap_event_observable.detach(observer))
    {
        logger::instance().warn(
            "deregister_gap_event_observer(0x%p) observer not registered",
            &observer);
    }
}

/**
 * @return true if an event on the connection is meant for the connectable.
 * Events which do not belong to a connection, such as advertising reports,
 * are meant for all connectables.
 */
static bool is_recipient(ble::profile::connectable const&   connectable,
                         uint16_t                           connection_handle)
{
    return (connection_handle == ble::gap::handle_invalid) or
           (connection_handle == connectable.gap.get_connection_handle());
}

/// @return true if the connectable can accept a new connection with the role.
static bool is_acceptor(ble::profile::connectable const&    connectable,
                        ble::gap::connection_role           role)
{
    ble::gap::connection_role const connectable_role = connectable.gap.get_role();

    return (not connectable.gap.is_connected()) and
           ((connectable_role == ble::gap::connection_role::any) or
            (connectable_role == role));
}

/// The connection whose CCCDs were restored before its connectable connected.
static uint16_t cccd_sync_pending = ble::gap::handle_invalid;

/// @return true if a connectable with a GATT server has the connection.
static bool cccd_sync(uint16_t connection_handle)
{
    bool found = false;
    ble_connectable_container.notify(
        [connection_handle, &found](ble::profile::connectable& connectable) {
            if (connectable.gap.get_connection_handle() != connection_handle)
            {
                return true;
            }

            found = true;
            if (connectable.gatts.event_observer)
            {
                connectable.service_container.cccd_for_each(
                    [connection_handle](ble::gatt::attribute& cccd) {
                        uint16_t          bits  = 0u;
                        ble_gatts_value_t value = {
                            .len     = sizeof(bits),
                            .offset  = 0u,
                            .p_value = reinterpret_cast<uint8_t*>(&bits)
                        };

                        uint32_t const error = sd_ble_gatts_value_get(
                            connection_handle, cccd.decl.handle, &value);

                        if ((error == NRF_SUCCESS) and (value.len == sizeof(bits)))
                        {
                            ble::gatt::service_container::cccd_set(cccd, bits);
                        }
                    });
            }
            return false;
        });

    return found;
}

void gatts_cccd_sync(uint16_t connection_handle)
{
    // The Nordic peer manager receives events before the connectable. It may
    // restore the CCCDs upon the event by which the connectable is connected.
    if (not cccd_sync(connection_handle))
    {
        cccd_sync_pending = connection_handle;
    }
}

/// Inform the service builders that discovery on the connection has failed.
static void discovery_failed_notify(uint16_t connection_handle)
{
    ble_connectable_container.notify(
        [connection_handle](ble::profile::connectable& connectable) {
            if (connectable.gattc.service_builder)
            {
                connectable.gattc.service_builder->discovery_failed(
                    connection_handle, ble::att::error_code::unknown);
            }
            return true;
        });
}

/**
 * Once an ATT transaction has timed out no further ATT requests may be made on
 * the connection, so disconnect. If the observer has already disconnected then
 * this does nothing.
 *
 * @see BLUETOOTH SPECIFICATION Version 5.0 | Vol 3, Part F
 * 3.3.3 Transaction
 */
static void att_timeout_disconnect(uint16_t connection_handle)
{
    ble_connectable_container.notify(
        [connection_handle](ble::profile::connectable& connectable) {
            if (connectable.gap.get_connection_handle() != connection_handle)
            {
                return true;
            }

            logger::instance().warn("ATT timeout: c: 0x%04x: disconnecting",
                                    connection_handle);
            connectable.gap.operations().disconnect(
                connection_handle,
                ble::hci::error_code::remote_user_terminated_connection);
            return false;
        });
}

static void gap_connected_notify(ble_gap_evt_t const& event_data)
{
    ble::gap::connection_role const role =
        (event_data.params.connected.role == BLE_GAP_ROLE_CENTRAL)
        ? ble::gap::connection_role::central
        : ble::gap::connection_role::peripheral;

    bool accepted = false;
    ble_connectable_container.notify(
        [&event_data, &accepted, role](ble::profile::connectable& connectable) {
            accepted = is_acceptor(connectable, role);
            if (accepted)
            {
                nordic::ble_gap_event_notify(
                    connectable.gap, BLE_GAP_EVT_CONNECTED, event_data);
            }
            return not accepted;
        });

    if (not accepted)
    {
        logger::instance().warn("GAP connect: h: 0x%04x: no connectable",
                                event_data.conn_handle);
    }
    else if (cccd_sync_pending == event_data.conn_handle)
    {
        cccd_sync(event_data.conn_handle);
    }

    cccd_sync_pending = ble::gap::handle_invalid;
}

static void gap_event_dispatch(enum BLE_GAP_EVTS    event_type,
                               ble_gap_evt_t const& event_data)
{
    // Notify the additional GAP observers (e.g. loggers) first so that
    // the event is reported prior to the connectable acting upon it.
    gap_event_observable.for_each(
        [event_type, &event_data](ble::gap::event_observer& observer) {
            nordic::ble_gap_event_notify(observer, event_type, event_data);
        });

    if (event_type == BLE_GAP_EVT_CONNECTED)
    {
        gap_connected_notify(event_data);
        return;
    }

    if (event_type == BLE_GAP_EVT_DISCONNECTED)
    {
        // There will be no response to a discovery request. Notify prior to
        // the connectable, which may release the service builder.
        discovery_failed_notify(event_data.conn_handle);
    }

    ble_connectable_container.notify(
        [event_type, &event_data](ble::profile::connectable& connectable) {
            if (is_recipient(connectable, event_data.conn_handle))
            {
                nordic::ble_gap_event_notify(
                    connectable.gap, event_type, event_data);
            }
            return true;
        });
}

static void gattc_event_dispatch(enum BLE_GATTC_EVTS    event_type,
                                 ble_gattc_evt_t const& event_data)
{
    if (event_type == BLE_GATTC_EVT_TIMEOUT)
    {
        // After an ATT timeout there are no further GATTC responses.
        discovery_failed_notify(event_data.conn_handle);
    }

    // Note that GATTC events are broken up into 2 parts:
    // gattc responses and discovery responses.
    // They are demultiplexed here into separate observers.
    // The Nordic response for reading by UUID marks the beginning
    // of the non-discovery responses.
    bool const is_discovery =
        (event_type < BLE_GATTC_EVT_CHAR_VAL_BY_UUID_READ_RSP);

    ble_connectable_container.notify(
        [event_type, &event_data, is_discovery](
            ble::profile::connectable& connectable) {
            if (is_discovery)
            {
                // Only the discovery which made the request receives the
                // response.
                if (connectable.gattc.service_builder and
                    connectable.gattc.service_builder->is_discovering(
                        event_data.conn_handle))
                {
                    ble_discovery_response(*connectable.gattc.service_builder,
                                           event_type, event_data);
                    return false;
                }
            }
            else if (connectable.gattc.event_observer and
                     is_recipient(connectable, event_data.conn_handle))
            {
                ble_gattc_event_notify(*connectable.gattc.event_observer,
                                       event_type, event_data);
            }
            return true;
        });

    if (event_type == BLE_GATTC_EVT_TIMEOUT)
    {
        att_timeout_disconnect(event_data.conn_handle);
    }
}

static void gatts_event_dispatch(enum BLE_GATTS_EVTS    event_type,
                                 ble_gatts_evt_t const& event_data)
{
    ble_connectable_container.notify(
        [event_type, &event_data](ble::profile::connectable& connectable) {
            if (is_recipient(connectable, event_data.conn_handle))
            {
                if (connectable.gatts.event_observer)
                {
                    ble_gatts_event_notify(*connectable.gatts.event_observer,
                                           event_type, event_data);
                }
                else
                {
                    ble_gatts_event_default(connectable,
                                            event_type, event_data);
                }
            }
            return true;
        });

    if (event_type == BLE_GATTS_EVT_TIMEOUT)
    {
        att_timeout_disconnect(event_data.conn_handle);
    }
}

static void nordic_ble_event_handler(ble_evt_t const *ble_event, void *context)
{
    ASSERT(context == &ble_connectable_container);
    (void)context;

    uint16_t const event_id = ble_event->header.evt_id;

    if ((event_id >= BLE_EVT_BASE) and       // Common BLE events.
        (event_id <= BLE_EVT_LAST))
    {
        nordic::ble_common_event_notify(
            nordic_common_event_observer,
            static_cast<enum BLE_COMMON_EVTS>(event_id),
            ble_event->evt.common_evt);
    }
    else if ((event_id >= BLE_GAP_EVT_BASE) and (event_id <= BLE_GAP_EVT_LAST))
    {
        gap_event_dispatch(static_cast<enum BLE_GAP_EVTS>(event_id),
                           ble_event->evt.gap_evt);
    }
    else if ((event_id >= BLE_GATTC_EVT_BASE) and (event_id <= BLE_GATTC_EVT_LAST))
    {
        gattc_event_dispatch(static_cast<enum BLE_GATTC_EVTS>(event_id),
                             ble_event->evt.gattc_evt);
    }
    else if ((event_id >= BLE_GATTS_EVT_BASE) and (event_id <= BLE_GATTS_EVT_LAST))
    {
        gatts_event_dispatch(static_cast<enum BLE_GATTS_EVTS>(event_id),
                             ble_event->evt.gatts_evt);
    }
    else
    {
        logger::instance().warn("Unknown nordic BLE event: 0x%02x", event_id);
    }
}

// The linker sorts the observers by section name. The suffix is the priority,
// [0, NRF_SDH_BLE_OBSERVER_PRIO_LEVELS - 1], where 0 is notified first. Use the
// lowest priority so that the SDK modules (ble_conn_state, peer_manager) have
// processed the event before the application is notified of it.
static_assert(NRF_SDH_BLE_OBSERVER_PRIO_LEVELS == 4);

// For whatever reason clang-tidy is not accepting the reason in parens.
// NOLINTNEXTLINE clang-diagnostic-unused-const-variable
static nrf_sdh_ble_evt_observer_t const sdh_ble_event_observer
    IN_SECTION(".sdh_ble_observers3") =
{
    .handler    = nordic_ble_event_handler,
    .p_context  = &ble_connectable_container
};

} // namespace nordic
