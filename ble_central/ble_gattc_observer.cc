/**
 * @file ble_central/ble_gattc_observer.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/profile_connectable.h"
#include "ble/gap_connection.h"
#include "ble_gattc_observer.h"
#include "ble_gap_connection.h"
#include "logger.h"

ble_gattc_observer::~ble_gattc_observer()
{
}

ble_gattc_observer::ble_gattc_observer() :
    super()
{
}

void ble_gattc_observer::read_characteristic_by_uuid_response(
    uint16_t                    connection_handle,
    ble::att::error_code        error_code,
    uint16_t                    error_handle,
    uint16_t                    characteristic_handle,
    void const*                 data,
    ble::att::length_t          length)
{
    super::read_characteristic_by_uuid_response(connection_handle,
                                                error_code,
                                                error_handle,
                                                characteristic_handle,
                                                data,
                                                length);

    ble_gap_connection& gap_connection =
        static_cast<ble_gap_connection&>(this->get_connectable()->gap);
    gap_connection.gattc_procedure_complete();
}

void ble_gattc_observer::read_response(
    uint16_t                    connection_handle,
    ble::att::error_code        error_code,
    uint16_t                    error_handle,
    uint16_t                    attribute_handle,
    void const*                 data,
    ble::att::length_t          offset,
    ble::att::length_t          length)
{
    super::read_response(connection_handle,
                         error_code,
                         error_handle,
                         attribute_handle,
                         data,
                         offset,
                         length);

    ble_gap_connection& gap_connection =
        static_cast<ble_gap_connection&>(this->get_connectable()->gap);
    gap_connection.gattc_procedure_complete();
}

void ble_gattc_observer::read_multi_response(
    uint16_t                    connection_handle,
    ble::att::error_code        error_code,
    uint16_t                    error_handle,
    void const*                 data,
    ble::att::length_t          length)
{
    super::read_multi_response(connection_handle,
                               error_code,
                               error_handle,
                               data,
                               length);

    ble_gap_connection& gap_connection =
        static_cast<ble_gap_connection&>(this->get_connectable()->gap);
    gap_connection.gattc_procedure_complete();
}

void ble_gattc_observer::write_response(
    uint16_t                    connection_handle,
    ble::att::error_code        error_code,
    uint16_t                    error_handle,
    ble::att::op_code           write_op_code,
    uint16_t                    attribute_handle,
    void const*                 data,
    ble::att::length_t          offset,
    ble::att::length_t          length)
{
    super::write_response(connection_handle,
                          error_code,
                          error_handle,
                          write_op_code,
                          attribute_handle,
                          data,
                          offset,
                          length);

    ble_gap_connection& gap_connection =
        static_cast<ble_gap_connection&>(this->get_connectable()->gap);
    gap_connection.gattc_procedure_complete();
}

void ble_gattc_observer::handle_notification(
    uint16_t                    connection_handle,
    ble::att::error_code        error_code,
    uint16_t                    error_handle,
    uint16_t                    attribute_handle,
    void const*                 data,
    ble::att::length_t          length)
{
    super::handle_notification(connection_handle,
                               error_code,
                               error_handle,
                               attribute_handle,
                               data,
                               length);

    logger& logger = logger::instance();
    logger.info("notification: c: 0x%04x, h: 0x%04x, length: %u",
                connection_handle, attribute_handle, length);
    logger.write_data(logger::level::info, data, length);
}

void ble_gattc_observer::handle_indication(
    uint16_t                    connection_handle,
    ble::att::error_code        error_code,
    uint16_t                    error_handle,
    uint16_t                    attribute_handle,
    void const*                 data,
    ble::att::length_t          length)
{
    super::handle_indication(connection_handle,
                             error_code,
                             error_handle,
                             attribute_handle,
                             data,
                             length);
}

void ble_gattc_observer::exchange_mtu_response(
    uint16_t                    connection_handle,
    ble::att::error_code        error_code,
    uint16_t                    error_handle,
    uint16_t                    server_rx_mtu_size)
{
    super::exchange_mtu_response(connection_handle,
                                 error_code,
                                 error_handle,
                                 server_rx_mtu_size);

    ble::gap::connection &gap_connection = this->get_connectable()->gap;
    gap_connection.get_negotiation_state().set_gatt_mtu_exchange_pending(false);
}

void ble_gattc_observer::timeout(
    uint16_t                    connection_handle,
    ble::att::error_code        error_code,
    uint16_t                    error_handle)
{
    super::timeout(connection_handle,
                   error_code,
                   error_handle);
}

void ble_gattc_observer::write_command_tx_completed(
    uint16_t                    connection_handle,
    ble::att::error_code        error_code,
    uint16_t                    error_handle,
    uint8_t                     count)
{
    super::write_command_tx_completed(connection_handle,
                                      error_code,
                                      error_handle,
                                      count);
}
