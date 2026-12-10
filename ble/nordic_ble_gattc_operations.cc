/**
 * @file ble/nordic_ble_gattc_operations.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/nordic_ble_gattc_operations.h"
#include "logger.h"
#include "nordic_error.h"

#include "ble.h"
#include "ble_gatt.h"
#include "ble_gattc.h"

namespace nordic
{

/**
 * Start a GATTC discovery procedure; log a failure.
 *
 * @param name              The name of the procedure, for logging.
 * @param discover          The softdevice call which starts the procedure.
 * @param gatt_handle_range The range of handles requested.
 * @param last_requested    Set to the handles requested on success.
 */
template <typename discover_func_type>
static std::errc discover(char const*                       name,
                          uint16_t                          connection_handle,
                          ble_gattc_handle_range_t const&   gatt_handle_range,
                          ble::att::handle_range&           last_requested,
                          discover_func_type&&              discover_func)
{
    logger& logger = logger::instance();

    logger.debug("gattc %s(c: 0x%04x, h: [0x%04x, 0x%04x])", name,
                 connection_handle,
                 gatt_handle_range.start_handle, gatt_handle_range.end_handle);

    uint32_t const error_code = discover_func();

    if (error_code == NRF_SUCCESS)
    {
        last_requested.first  = gatt_handle_range.start_handle;
        last_requested.second = gatt_handle_range.end_handle;
    }
    else
    {
        logger.error("gattc %s(c: 0x%04x, h: [0x%04x, 0x%04x]) "
                     "failed: 0x%04x '%s'", name, connection_handle,
                     gatt_handle_range.start_handle, gatt_handle_range.end_handle,
                     error_code, nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

std::errc ble_gattc_discovery_operations::discover_primary_services(
    uint16_t connection_handle,
    uint16_t gatt_handle_start,
    uint16_t gatt_handle_stop)
{
    // The softdevice takes only the start handle: it searches to the last
    // handle and reports the services found in the range of each response.
    // The stop handle is recorded as the range requested.
    ble_gattc_handle_range_t const gatt_handle_range = {
        .start_handle = gatt_handle_start,
        .end_handle   = gatt_handle_stop
    };

    return discover("discover_primary_services", connection_handle,
                    gatt_handle_range, this->last_requested_,
                    [&]() {
                        return sd_ble_gattc_primary_services_discover(
                            connection_handle, gatt_handle_start, nullptr);
                    });
}

std::errc ble_gattc_discovery_operations::discover_service_relationships(
    uint16_t            connection_handle,
    uint16_t            gatt_handle_start,
    uint16_t            gatt_handle_stop)
{
    ble_gattc_handle_range_t const gatt_handle_range = {
        .start_handle = gatt_handle_start,
        .end_handle   = gatt_handle_stop
    };

    return discover("discover_service_relationships", connection_handle,
                    gatt_handle_range, this->last_requested_,
                    [&]() {
                        return sd_ble_gattc_relationships_discover(
                            connection_handle, &gatt_handle_range);
                    });
}

std::errc ble_gattc_discovery_operations::discover_characteristics(
    uint16_t            connection_handle,
    uint16_t            gatt_handle_start,
    uint16_t            gatt_handle_stop)
{
    ble_gattc_handle_range_t const gatt_handle_range = {
        .start_handle = gatt_handle_start,
        .end_handle   = gatt_handle_stop
    };

    return discover("discover_characteristics", connection_handle,
                    gatt_handle_range, this->last_requested_,
                    [&]() {
                        return sd_ble_gattc_characteristics_discover(
                            connection_handle, &gatt_handle_range);
                    });
}

std::errc ble_gattc_discovery_operations::discover_descriptors(
    uint16_t            connection_handle,
    uint16_t            gatt_handle_start,
    uint16_t            gatt_handle_stop)
{
    ble_gattc_handle_range_t const gatt_handle_range = {
        .start_handle = gatt_handle_start,
        .end_handle   = gatt_handle_stop
    };

    return discover("discover_descriptors", connection_handle,
                    gatt_handle_range, this->last_requested_,
                    [&]() {
                        return sd_ble_gattc_descriptors_discover(
                            connection_handle, &gatt_handle_range);
                    });
}

std::errc ble_gattc_discovery_operations::discover_attributes(
    uint16_t            connection_handle,
    uint16_t            gatt_handle_start,
    uint16_t            gatt_handle_stop)
{
    ble_gattc_handle_range_t const gatt_handle_range = {
        .start_handle = gatt_handle_start,
        .end_handle   = gatt_handle_stop
    };

    return discover("discover_attributes", connection_handle,
                    gatt_handle_range, this->last_requested_,
                    [&]() {
                        return sd_ble_gattc_attr_info_discover(
                            connection_handle, &gatt_handle_range);
                    });
}

std::errc ble_gattc_operations::read(
    uint16_t            connection_handle,
    uint16_t            attribute_handle,
    ble::att::length_t  offset)
{
    logger& logger = logger::instance();

    logger.debug("gattc read(c: 0x%04x, h: 0x%04x, offset: %u)",
                 connection_handle, attribute_handle, offset);

    uint32_t const error_code = sd_ble_gattc_read(connection_handle,
                                                  attribute_handle,
                                                  offset);
    if (error_code != NRF_SUCCESS)
    {
        logger.error("gattc read(c: 0x%04x, h: 0x%04x) failed: 0x%04x '%s'",
                     connection_handle, attribute_handle,
                     error_code, nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

/**
 * Perform a GATTC write procedure; log a failure.
 *
 * @param name     The name of the write, for logging.
 * @param write_op The write operation: BLE_GATT_OP_*.
 * @param flags    BLE_GATT_EXEC_WRITE_FLAG_PREPARED_WRITE (execute) or
 *                 BLE_GATT_EXEC_WRITE_FLAG_PREPARED_CANCEL (cancel).
 *                 The softdevice uses the flags only for
 *                 BLE_GATT_OP_EXEC_WRITE_REQ; pass 0 for other writes.
 */
static std::errc gattc_write(char const*        name,
                             uint8_t            write_op,
                             uint8_t            flags,
                             uint16_t           connection_handle,
                             uint16_t           attribute_handle,
                             void const*        data,
                             ble::att::length_t offset,
                             ble::att::length_t length)
{
    logger& logger = logger::instance();

    logger.debug("gattc %s(c: 0x%04x, h: 0x%04x, offset: %u, length: %u)",
                 name, connection_handle, attribute_handle, offset, length);

    ble_gattc_write_params_t const write_params = {
        .write_op   = write_op,
        .flags      = flags,
        .handle     = attribute_handle,
        .offset     = offset,
        .len        = length,
        .p_value    = static_cast<uint8_t const*>(data)
    };

    uint32_t const error_code = sd_ble_gattc_write(connection_handle,
                                                   &write_params);
    if (error_code != NRF_SUCCESS)
    {
        logger.error("gattc %s(c: 0x%04x, h: 0x%04x) failed: 0x%04x '%s'",
                     name, connection_handle, attribute_handle,
                     error_code, nordic_error_string(error_code));
    }
    else if (write_op == BLE_GATT_OP_EXEC_WRITE_REQ)
    {
        // Recorded for the Write Response; see gattc_execute_write_cancelled().
        gattc_execute_write_sent(connection_handle,
                                 flags == BLE_GATT_EXEC_WRITE_FLAG_PREPARED_CANCEL);
    }

    return nordic_to_system_error(error_code);
}

std::errc ble_gattc_operations::write_request(
    uint16_t            connection_handle,
    uint16_t            attribute_handle,
    void const*         data,
    ble::att::length_t  offset,
    ble::att::length_t  length)
{
    return gattc_write("write_request", BLE_GATT_OP_WRITE_REQ, 0u,
                       connection_handle, attribute_handle,
                       data, offset, length);
}

std::errc ble_gattc_operations::write_command(
    uint16_t            connection_handle,
    uint16_t            attribute_handle,
    void const*         data,
    ble::att::length_t  offset,
    ble::att::length_t  length)
{
    return gattc_write("write_command", BLE_GATT_OP_WRITE_CMD, 0u,
                       connection_handle, attribute_handle,
                       data, offset, length);
}

std::errc ble_gattc_operations::write_command_signed(
    uint16_t            connection_handle,
    uint16_t            attribute_handle,
    void const*         data,
    ble::att::length_t  offset,
    ble::att::length_t  length)
{
    return gattc_write("write_command_signed", BLE_GATT_OP_SIGN_WRITE_CMD, 0u,
                       connection_handle, attribute_handle,
                       data, offset, length);
}

std::errc ble_gattc_operations::write_prepare(
    uint16_t            connection_handle,
    uint16_t            attribute_handle,
    void const*         data,
    ble::att::length_t  offset,
    ble::att::length_t  length)
{
    return gattc_write("write_prepare", BLE_GATT_OP_PREP_WRITE_REQ, 0u,
                       connection_handle, attribute_handle,
                       data, offset, length);
}

std::errc ble_gattc_operations::write_execute(
    uint16_t            connection_handle,
    uint16_t            attribute_handle,
    void const*         data,
    ble::att::length_t  offset,
    ble::att::length_t  length)
{
    // An Execute Write Request has no handle, offset or value;
    // the softdevice ignores them.
    return gattc_write("write_execute", BLE_GATT_OP_EXEC_WRITE_REQ,
                       BLE_GATT_EXEC_WRITE_FLAG_PREPARED_WRITE,
                       connection_handle, attribute_handle,
                       data, offset, length);
}

std::errc ble_gattc_operations::write_cancel(
    uint16_t            connection_handle,
    uint16_t            attribute_handle,
    void const*         data,
    ble::att::length_t  offset,
    ble::att::length_t  length)
{
    // An Execute Write Request which cancels the prepared writes.
    return gattc_write("write_cancel", BLE_GATT_OP_EXEC_WRITE_REQ,
                       BLE_GATT_EXEC_WRITE_FLAG_PREPARED_CANCEL,
                       connection_handle, attribute_handle,
                       data, offset, length);
}

std::errc ble_gattc_operations::handle_value_confirm(
    uint16_t            connection_handle,
    uint16_t            attribute_handle)
{
    logger& logger = logger::instance();

    logger.debug("gattc handle_value_confirm(c: 0x%04x, h: 0x%04x)",
                 connection_handle, attribute_handle);

    uint32_t const error_code = sd_ble_gattc_hv_confirm(connection_handle,
                                                        attribute_handle);
    if (error_code != NRF_SUCCESS)
    {
        logger.error("gattc handle_value_confirm(c: 0x%04x, h: 0x%04x) "
                     "failed: 0x%04x '%s'", connection_handle, attribute_handle,
                     error_code, nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

std::errc ble_gattc_operations::exchange_mtu_request(
    uint16_t            connection_handle,
    ble::att::length_t  mtu_size)
{
    logger& logger = logger::instance();

    logger.info("gattc exchange_mtu_request(c: 0x%04x, mtu: %u)",
                 connection_handle, mtu_size);

    uint32_t error_code = sd_ble_gattc_exchange_mtu_request(connection_handle,
                                                            mtu_size);
    if (error_code == NRF_SUCCESS)
    {
        this->mtu_size_requested_ = mtu_size;
    }
    else
    {
        logger.error("sd_ble_gattc_exchange_mtu_request(c: 0x%04x, mtu: %u): "
                     "failed: 0x%04x '%s'", connection_handle, mtu_size,
                     error_code, nordic_error_string(error_code));
    }

    return nordic_to_system_error(error_code);
}

} // namespace nordic
