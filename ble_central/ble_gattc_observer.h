/**
 * @file ble_central/ble_gattc_observer.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/gattc_event_observer.h"

/**
 * The nrf/ble_central GATT client observer: it logs notifications, completes
 * the MTU exchange negotiation and, upon each read or write response,
 * retries an MTU exchange request which was refused as busy. A failed write,
 * the CCCD write which enables notifications, disconnects to retry.
 */
class ble_gattc_observer: public ble::gattc::event_observer
{
private:
    using super = ble::gattc::event_observer;

public:
    virtual ~ble_gattc_observer() override                      = default;

    ble_gattc_observer(ble_gattc_observer const&)               = delete;
    ble_gattc_observer(ble_gattc_observer &&)                   = delete;
    ble_gattc_observer& operator=(ble_gattc_observer const&)    = delete;
    ble_gattc_observer& operator=(ble_gattc_observer&&)         = delete;

    ble_gattc_observer()                                        = default;

protected:
    virtual void read_characteristic_by_uuid_response(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle,
        uint16_t                    characteristic_handle,
        void const*                 data,
        ble::att::length_t          length) override;

    virtual void read_response(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle,
        uint16_t                    attribute_handle,
        void const*                 data,
        ble::att::length_t          offset,
        ble::att::length_t          length) override;

    virtual void read_multi_response(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle,
        void const*                 data,
        ble::att::length_t          length) override;

    virtual void write_response(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle,
        ble::att::op_code           write_op_code,
        uint16_t                    attribute_handle,
        void const*                 data,
        ble::att::length_t          offset,
        ble::att::length_t          length) override;

    virtual void handle_notification(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle,
        uint16_t                    attribute_handle,
        void const*                 data,
        ble::att::length_t          length) override;

    virtual void exchange_mtu_response(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle,
        uint16_t                    server_rx_mtu_size) override;

};
