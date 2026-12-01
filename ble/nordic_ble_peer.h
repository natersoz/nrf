/**
 * @file ble/nordic_ble_peer.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

void ble_peer_init();

/// @return true once ble_peer_init() has initialized the Nordic peer manager.
bool ble_peer_is_initialized();

