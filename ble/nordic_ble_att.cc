/**
 * @file ble/nordic_ble_att.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/uuid.h"
#include "ble/nordic_ble_att.h"
#include "logger.h"
#include "project_assert.h"

#include <ble.h>
#include <ble_gatt.h>

namespace nordic
{

ble::att::uuid to_att_uuid(ble_uuid_t const& nrf_uuid)
{
    if (nrf_uuid.type == BLE_UUID_TYPE_BLE)
    {
        return ble::att::uuid(nrf_uuid.uuid);
    }

    ble::att::uuid uuid;
    uint8_t uuid_len = 0u;
    uint32_t const error_code =
        sd_ble_uuid_encode(&nrf_uuid, &uuid_len, uuid.data);

    if (error_code != NRF_SUCCESS)
    {
        // BLE_UUID_TYPE_UNKNOWN cannot be encoded. The 128-bit UUID is not in
        // the softdevice table: it was not added, or the table is full.
        logger::instance().warn("to_att_uuid(type: %u, uuid: 0x%04x): "
                                "sd_ble_uuid_encode() failed: 0x%04x",
                                nrf_uuid.type, nrf_uuid.uuid, error_code);
        return ble::att::uuid();
    }

    return uuid.reverse();
}

ble::att::uuid to_att_uuid(ble_uuid128_t const& nrf_uuid)
{
    // Nordic stores the 128-bit uuid little endian.
    return ble::att::uuid(nrf_uuid.uuid128).reverse();
}

ble_uuid128_t from_att_uuid_128(ble::att::uuid const& att_uuid)
{
    ble_uuid128_t const uuid_128 = {
        .uuid128 = {
            att_uuid.data[15u], att_uuid.data[14u], att_uuid.data[13u], att_uuid.data[12u],
            att_uuid.data[11u], att_uuid.data[10u],
            att_uuid.data[ 9u], att_uuid.data[ 8u],
            att_uuid.data[ 7u], att_uuid.data[ 6u],
            att_uuid.data[ 5u], att_uuid.data[ 4u], att_uuid.data[ 3u],
            att_uuid.data[ 2u], att_uuid.data[ 1u], att_uuid.data[ 0u]
        }
    };

    return uuid_128;
}

ble_uuid_t from_att_uuid_16(ble::att::uuid const& uuid)
{
    ASSERT(uuid.is_ble() and (uuid.get_u32() <= UINT16_MAX));

    ble_uuid_t const nrf_uuid = {
        .uuid = uuid.get_u16(),
        .type = BLE_UUID_TYPE_BLE
    };

    return nrf_uuid;
}

uint16_t from_att_error_code(ble::att::error_code error_code)
{
    if (error_code == ble::att::error_code::success)
    {
        return BLE_GATT_STATUS_SUCCESS;
    }

    if (error_code == ble::att::error_code::unknown)
    {
        return BLE_GATT_STATUS_UNKNOWN;
    }

    if (error_code >= ble::att::error_code::vendor_extension_begin)
    {
        return static_cast<uint16_t>(error_code);
    }

    return static_cast<uint16_t>(error_code) + BLE_GATT_STATUS_ATTERR_INVALID;
}

ble::att::error_code to_att_error_code(uint16_t nordic_error_code)
{
    if (nordic_error_code == BLE_GATT_STATUS_SUCCESS)
    {
        return ble::att::error_code::success;
    }

    // ATT error codes, [0x01, 0xff], are offset by BLE_GATT_STATUS_ATTERR_INVALID.
    // These include the application errors and the common profile errors.
    if ((nordic_error_code >  BLE_GATT_STATUS_ATTERR_INVALID) and
        (nordic_error_code <= BLE_GATT_STATUS_ATTERR_CPS_OUT_OF_RANGE))
    {
        return static_cast<ble::att::error_code>(
            nordic_error_code - BLE_GATT_STATUS_ATTERR_INVALID);
    }

    // Any other code is not an ATT error.
    if (nordic_error_code > BLE_GATT_STATUS_ATTERR_CPS_OUT_OF_RANGE)
    {
        return static_cast<ble::att::error_code>(nordic_error_code);
    }

    return ble::att::error_code::unknown;
}

static_assert((BLE_GATT_STATUS_ATTERR_CPS_OUT_OF_RANGE + 1u) ==
              static_cast<uint16_t>(ble::att::error_code::vendor_extension_begin));

ble::gatt::properties to_att_properties(ble_gatt_char_props_t props,
                                        bool                  has_extended)
{
    uint16_t const prop_bits =
        (props.broadcast       ? ble::gatt::properties::broadcast              : ble::gatt::properties::none) |
        (props.read            ? ble::gatt::properties::read                   : ble::gatt::properties::none) |
        (props.write_wo_resp   ? ble::gatt::properties::write_without_response : ble::gatt::properties::none) |
        (props.write           ? ble::gatt::properties::write                  : ble::gatt::properties::none) |
        (props.notify          ? ble::gatt::properties::notify                 : ble::gatt::properties::none) |
        (props.indicate        ? ble::gatt::properties::indicate               : ble::gatt::properties::none) |
        (props.auth_signed_wr  ? ble::gatt::properties::write_with_signature   : ble::gatt::properties::none) |
        (has_extended          ? ble::gatt::properties::extended               : ble::gatt::properties::none) ;

    ble::gatt::properties const properties(prop_bits);
    return properties;
}

ble::att::op_code to_att_write_op_code(uint8_t nordic_gatt_write_op)
{
    switch (nordic_gatt_write_op)
    {
    case  BLE_GATT_OP_INVALID:          return ble::att::op_code::invalid;
    case  BLE_GATT_OP_WRITE_REQ:        return ble::att::op_code::write_request;
    case  BLE_GATT_OP_WRITE_CMD:        return ble::att::op_code::write_command;
    case  BLE_GATT_OP_SIGN_WRITE_CMD:   return ble::att::op_code::write_signed_command;
    case  BLE_GATT_OP_PREP_WRITE_REQ:   return ble::att::op_code::write_prepare_request;
    case  BLE_GATT_OP_EXEC_WRITE_REQ:   return ble::att::op_code::write_execute_request;
    default:                            return ble::att::op_code::invalid;
    }
}

} // namespace nordic
