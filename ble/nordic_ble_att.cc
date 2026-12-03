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
        // the softdevice table, most likely because the table is full.
        logger::instance().warn("to_att_uuid(type: %u): unknown UUID: 0x%04x",
                                nrf_uuid.type, error_code);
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

ble::gatt::properties to_att_properties(ble_gatt_char_props_t     props,
                                        ble_gatt_char_ext_props_t props_ext)
{
    uint16_t const prop_bits =
        (props.broadcast       ? ble::gatt::properties::broadcast              : ble::gatt::properties::none) |
        (props.read            ? ble::gatt::properties::read                   : ble::gatt::properties::none) |
        (props.write_wo_resp   ? ble::gatt::properties::write_without_response : ble::gatt::properties::none) |
        (props.write           ? ble::gatt::properties::write                  : ble::gatt::properties::none) |
        (props.notify          ? ble::gatt::properties::notify                 : ble::gatt::properties::none) |
        (props.indicate        ? ble::gatt::properties::indicate               : ble::gatt::properties::none) |
        (props.auth_signed_wr  ? ble::gatt::properties::write_with_signature   : ble::gatt::properties::none) |
        (props_ext.reliable_wr ? ble::gatt::properties::write_reliable         : ble::gatt::properties::none) |
        (props_ext.wr_aux      ? ble::gatt::properties::write_aux              : ble::gatt::properties::none) ;

    ble::gatt::properties const properties(prop_bits);
    return properties;
}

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

#if 0   /// @todo remove once tested.
ble::att::error_code nordic_gatts_to_att_error(uint16_t nordic_error)
{
    if (nordic_error == BLE_GATT_STATUS_SUCCESS)
    {
        return ble::att::error_code::success;
    }

    if ((nordic_error == BLE_GATT_STATUS_UNKNOWN) or
        (nordic_error == BLE_GATT_STATUS_ATTERR_INVALID))
    {
        return ble::att::error_code::unknown;
    }

    if ((nordic_error > BLE_GATT_STATUS_ATTERR_INVALID) and
        (nordic_error < BLE_GATT_STATUS_ATTERR_RFU_RANGE1_BEGIN))
    {
        return static_cast<ble::att::error_code>(nordic_error - BLE_GATT_STATUS_ATTERR_INVALID);
    }

    uint16_t vendor_specific = nordic_error - BLE_GATT_STATUS_ATTERR_INVALID;
    vendor_specific += static_cast<uint16_t>(ble::att::error_code::vendor_extension_begin);
    return static_cast<ble::att::error_code>(vendor_specific);
}

/** @brief Encode a @ref ble_uuid_t structure into little endian raw UUID bytes (16-bit or 128-bit).
 *
 * @note The pointer to the destination buffer p_uuid_le may be NULL, in which case only the validity and size of p_uuid is computed.
 *
 * @param[in]   p_uuid        Pointer to a @ref ble_uuid_t structure that will be encoded into bytes.
 * @param[out]  p_uuid_le_len Pointer to a uint8_t that will be filled with the encoded length (2 or 16 bytes).
 * @param[out]  p_uuid_le     Pointer to a buffer where the little endian raw UUID bytes (2 or 16) will be stored.
 *
 * @retval ::NRF_SUCCESS Successfully encoded into the buffer.
 * @retval ::NRF_ERROR_INVALID_ADDR Invalid pointer supplied.
 * @retval ::NRF_ERROR_INVALID_PARAM Invalid UUID type.
 */
uint32_t sd_ble_uuid_encode(ble_uuid_t const *p_uuid,
                            uint8_t *p_uuid_le_len, uint8_t *p_uuid_le));

#endif

} // namespace nordic
