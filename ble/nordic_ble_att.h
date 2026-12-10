/**
 * @file ble/nordic_ble_att.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/att.h"
#include "ble/uuid.h"
#include "ble/gatt_declaration.h"

#include <ble_gatt.h>

#include <cstdint>

namespace nordic
{

/**
 * Convert the Nordic ble_uuid_t type to ble::att::uuid type.
 * @note A 128-bit uuid must be in the softdevice table in order to be converted:
 * added by sd_ble_uuid_vs_add() or by GATTC discovery;
 * @see nordic::ble_stack::set_gatt_uuid_auto_add().
 *
 * @param uuid The Nordic uuid abbreviated type.
 *
 * @return ble::att::uuid The generic uuid type. The nil uuid if the uuid is not
 *                        known to the softdevice (BLE_UUID_TYPE_UNKNOWN).
 */
ble::att::uuid to_att_uuid(ble_uuid_t const& uuid);

/**
 * Convert a Nordic 128-bit ble_uuid128_t to the ble::att::uuid type.
 *
 * @note Nordic stores the 128-bit uuid little-endian; ble::att::uuid stores
 * it big-endian. The byte order is reversed:
 *     ble::att::uuid[0]  -> Nordic UUID[15]
 *     ...
 *     ble::att::uuid[15] -> Nordic UUID[0]
 * Nordic UUID bytes [12:13] hold the 16-bit alias of a vendor UUID, which
 * are ble::att::uuid bytes [2:3].
 */
ble::att::uuid to_att_uuid(ble_uuid128_t const& uuid);

/**
 * Convert a ble::att::uuid to a Nordic 128-bit ble_uuid128_t; the byte order
 * is reversed. Used to add a vendor UUID with sd_ble_uuid_vs_add().
 */
ble_uuid128_t from_att_uuid_128(ble::att::uuid const& uuid);

/**
 * Convert a 16-bit Bluetooth SIG ble::att::uuid to a Nordic ble_uuid_t of
 * type BLE_UUID_TYPE_BLE.
 *
 * @note The uuid must be a Bluetooth SIG uuid whose value fits in 16 bits;
 * this is asserted. Without asserts a 32-bit uuid is cut to its low 16 bits.
 */
ble_uuid_t    from_att_uuid_16 (ble::att::uuid const& uuid);

/**
 * Convert a generic ble::att::error_code which is based on
 * Bluetooth Core Specification 5.0, Vol 3, Part F
 * Section 3.4.1.1 Error Response, Table 3.3: Error Codes
 * into a Nordic error code. Nordic offsets the ATT error codes by
 * BLE_GATT_STATUS_ATTERR_INVALID (0x0100).
 *
 * @param error_code @see ble::att::error_code
 * @return uint16_t The Nordic equivalent error code.
 */
uint16_t from_att_error_code(ble::att::error_code error_code);

/// Convert a Nordic error code into a BLE Core ble::att::error_code.
ble::att::error_code to_att_error_code(uint16_t nordic_error_code);

/**
 * Convert the properties found by characteristic discovery.
 *
 * @param props        The Nordic characteristic properties.
 * @param has_extended true if the characteristic has an extended properties
 *                     descriptor. Sets ble::gatt::properties::extended.
 *                     The values of the extended properties are not known.
 */
ble::gatt::properties to_att_properties(ble_gatt_char_props_t props,
                                        bool                  has_extended);

/**
 * Convert from Nordic BLE_GATT_WRITE_OPS GATT Write operation type to
 * ble::att::op_code type.
 *
 * @note BLE_GATT_OP_EXEC_WRITE_REQ is converted to write_execute_request
 * whether the request executed or cancelled the prepared writes;
 * @see nordic::gattc_execute_write_cancelled().
 */
ble::att::op_code to_att_write_op_code(uint8_t nordic_gatt_write_op);

} // namespace nordic
