/**
 * @file ble/gattc_event_observer.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "ble/att.h"
#include "ble/uuid.h"
#include "ble/profile_connectable_accessor.h"

#include <cstdint>

namespace ble
{
namespace gattc
{

/**
 * @class ble::gattc::event_observer
 * The Generic Attribute (GATT) Client observer.
 *
 * When error_code is not ble::att::error_code::success a response carries no
 * value: data is nullptr, length is zero and the attribute handle is
 * ble::att::handle_invalid. The error_handle is the attribute handle which
 * caused the error.
 */
class event_observer: public ble::profile::connectable_accessor
{
public:
    virtual ~event_observer()                        = default;

    event_observer()                                 = default;
    event_observer(event_observer const&)            = delete;
    event_observer(event_observer &&)                = delete;
    event_observer& operator=(event_observer const&) = delete;
    event_observer& operator=(event_observer&&)      = delete;

    /**
     * Read Using Characteristic UUID response: called once for each handle and
     * value pair returned. When the server returned no value, called once with
     * error_code ble::att::error_code::attribute_not_found.
     */
    virtual void read_characteristic_by_uuid_response(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle,
        uint16_t                    characteristic_handle,
        void const*                 data,
        ble::att::length_t          length
        )
        {
            (void)connection_handle;
            (void)error_code;
            (void)error_handle;
            (void)characteristic_handle;
            (void)data;
            (void)length;
        }

    /** Read Response or Read Blob Response; offset is that of the request. */
    virtual void read_response(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle,
        uint16_t                    attribute_handle,
        void const*                 data,
        ble::att::length_t          offset,
        ble::att::length_t          length
        )
        {
            (void)connection_handle;
            (void)error_code;
            (void)error_handle;
            (void)attribute_handle;
            (void)data;
            (void)offset;
            (void)length;
        }

    /** Read Multiple Response: the values, concatenated without lengths. */
    virtual void read_multi_response(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle,
        void const*                 data,
        ble::att::length_t          length
        )
        {
            (void)connection_handle;
            (void)error_code;
            (void)error_handle;
            (void)data;
            (void)length;
        }

    /**
     * Write, Prepare Write or Execute Write Response. write_op_code is the
     * request being answered; a cancelled Execute Write is reported as
     * ble::att::op_code::write_execute_cancel.
     */
    virtual void write_response(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle,
        ble::att::op_code           write_op_code,
        uint16_t                    attribute_handle,
        void const*                 data,
        ble::att::length_t          offset,
        ble::att::length_t          length
        )
        {
            (void)connection_handle;
            (void)error_code;
            (void)error_handle;
            (void)write_op_code;
            (void)attribute_handle;
            (void)data;
            (void)offset;
            (void)length;
        }

    /** Handle Value Notification from the server; nothing is sent in reply. */
    virtual void handle_notification(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle,
        uint16_t                    attribute_handle,
        void const*                 data,
        ble::att::length_t          length
        )
        {
            (void)connection_handle;
            (void)error_code;
            (void)error_handle;
            (void)attribute_handle;
            (void)data;
            (void)length;
        }

    /**
     * The peer must receive a confirmation, otherwise its ATT transaction times
     * out. By default the indication is confirmed. An override must confirm it,
     * by calling this method or gattc::operations::handle_value_confirm().
     */
    virtual void handle_indication(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle,
        uint16_t                    attribute_handle,
        void const*                 data,
        ble::att::length_t          length
        );

    /**
     * Exchange MTU Response. Upon failure server_rx_mtu_size is
     * ble::att::mtu_length_minimum.
     */
    virtual void exchange_mtu_response(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle,
        uint16_t                    server_rx_mtu_size
        )
        {
            (void)connection_handle;
            (void)error_code;
            (void)error_handle;
            (void)server_rx_mtu_size;
        }

    /**
     * The server did not respond to a request in time. No further ATT
     * procedure can be performed on the connection; the event dispatcher
     * disconnects it after the observers are notified.
     * error_code is always ble::att::error_code::unknown and error_handle
     * carries no meaning.
     */
    virtual void timeout(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle
        )
        {
            (void)connection_handle;
            (void)error_code;
            (void)error_handle;
        }

    /**
     * Write Without Response transmission complete.
     * @param count The number of Write Commands whose transmission completed.
     */
    virtual void write_command_tx_completed(
        uint16_t                    connection_handle,
        ble::att::error_code        error_code,
        uint16_t                    error_handle,
        uint8_t                     count
        )
        {
            (void)connection_handle;
            (void)error_code;
            (void)error_handle;
            (void)count;
        }
};

} // namespace gattc
} // namespace ble
