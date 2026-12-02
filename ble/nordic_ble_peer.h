/**
 * @file ble/nordic_ble_peer.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include <cstdint>

void ble_peer_init();

/// @return true once ble_peer_init() has initialized the Nordic peer manager.
bool ble_peer_is_initialized();

/**
 * @return true if the peer of the connection has a stored bond.
 * The peer manager identifies a bonded peer when the connection is made;
 * a peer which bonds during the connection is not bonded until pairing
 * completes.
 */
bool ble_peer_is_bonded(uint16_t connection_handle);

/**
 * Delete all of the stored bonds and wait for the peer manager to finish.
 * Call after ble_peer_init() and before advertising or scanning starts;
 * there must be no connections. The peer manager events are dispatched from
 * the SoftDevice interrupt, so this function may wait in thread mode.
 *
 * @return bool true if the bonds were deleted.
 */
bool ble_peer_delete_all();

