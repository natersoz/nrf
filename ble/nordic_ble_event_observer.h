/**
 * @file nordic_ble_event_observer.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/common_event_observer.h"      // BLE event observer interfaces
#include "ble/gap_event_observer.h"
#include "ble/gattc_event_observer.h"
#include "ble/gattc_discovery_observer.h"
#include "ble/gatts_event_observer.h"
#include "ble/profile_connectable.h"

#include <ble.h>                            // Nordic BLE softdevice headers
#include <ble_gap.h>
#include <ble_gattc.h>
#include <ble_gatts.h>

#include <cstdint>

namespace nordic
{
void ble_common_event_notify(ble::common::event_observer&   observer,
                             enum BLE_COMMON_EVTS           event_type,
                             ble_common_evt_t const&        event_data);

void ble_gap_event_notify(ble::gap::event_observer&         observer,
                          enum BLE_GAP_EVTS                 gap_event_type,
                          ble_gap_evt_t const&              gap_event_data);

void ble_gatts_event_notify(ble::gatts::event_observer&     observer,
                            enum BLE_GATTS_EVTS             gatts_event_type,
                            ble_gatts_evt_t const&          gatts_event_data);

/**
 * Reply to the GATTS events which require a reply when the connectable has no
 * GATTS event observer; i.e. it is a GATT client only. The softdevice always
 * contains a GATT server, so the peer may send it requests.
 */
void ble_gatts_event_default(ble::profile::connectable&     connectable,
                             enum BLE_GATTS_EVTS            gatts_event_type,
                             ble_gatts_evt_t const&         gatts_event_data);

void ble_gattc_event_notify(ble::gattc::event_observer&     observer,
                            enum BLE_GATTC_EVTS             event_type,
                            ble_gattc_evt_t const&          event_data);

void ble_discovery_response(ble::gattc::discovery_observer& observer,
                            enum BLE_GATTC_EVTS             event_type,
                            ble_gattc_evt_t const&          event_data);

/**
 * Set the CCCDs of the connectable's GATT server to the values which the
 * softdevice holds for the connection. Call this when they have been restored
 * for a bonded peer, since the peer does not write them.
 * If the connectable is not yet connected this is done once it is.
 */
void gatts_cccd_sync(uint16_t connection_handle);

/**
 * Enable the Nordic softdevice events to be observed by the
 * ble::profile::connectable class.
 *
 * @param ble_connectable The ble::profile::connectable reference to receive
 *                        BLE events.
 */
void register_ble_connectable(ble::profile::connectable& ble_connectable);

/**
 * Disable the Nordic softdevice events from being observed by the
 * ble::profile::connectable class.
 *
 * @param ble_connectable The ble::profile::connectable reference to disable
 *                        receiving BLE events.
 */
void deregister_ble_connectable(ble::profile::connectable& ble_connectable);

/**
 * Register an additional GAP event observer, such as ble::gap::event_logger,
 * to receive Nordic softdevice GAP events. These observers are notified prior
 * to the registered ble::profile::connectable objects.
 *
 * @param observer The GAP event observer to receive GAP events.
 */
void register_gap_event_observer(ble::gap::event_observer& observer);

/**
 * Stop an additional GAP event observer from receiving GAP events.
 *
 * @param observer The GAP event observer to remove.
 */
void deregister_gap_event_observer(ble::gap::event_observer& observer);

} // namespace nordic
