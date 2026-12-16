# ble::att, ble::hci and ble::common

Conventions: deleted copy/move constructors and assignment operators are omitted (unless tagged `copyable`, every class is non-copyable); long parameter lists are elided as `(...)`; very large enums show a sample of values plus a count; `‹ ›` stands for C++ template angle brackets and `∗` for a trailing pointer; grey boxes are types from outside `ble/`.

```mermaid
classDiagram
namespace external {
    class ext_boost_uuid["boost::uuids::uuid"] {
        <<external>>
    }
}
namespace ble_att {
    class att_handle_range["handle_range"] {
        <<typedef>>
        std::pair‹uint16_t, uint16_t›
    }
    class att_length_t["length_t"] {
        <<typedef>>
        uint16_t
    }
    class att_signed_length_t["signed_length_t"] {
        <<typedef>>
        std::make_signed‹length_t›::type
    }
    class att_permissions["permissions"] {
        <<enumeration>>
        readable = 0x01
        writeable = 0x02
        read_write = 0x03
        encryption_required = 0x04
        authentication_required = 0x08
        authorization_required = 0x10
    }
    class att_error_code["error_code : uint16_t"] {
        <<enumeration>>
        success = 0x00
        invalid_handle = 0x01
        read_not_permitted = 0x02
        write_not_permitted = 0x03
        invalid_pdu = 0x04
        insufficient_authentication = 0x05
        request_not_supported = 0x06
        invalid_offset = 0x07
        insufficient_authorization = 0x08
        prepare_queue_full = 0x09
        attribute_not_found = 0x0a
        attribute_not_long = 0x0b
        insufficient_encryption_key_size = 0x0c
        invalid_attribute_value_length = 0x0d
        unlikely_error = 0x0e
        insufficient_encryption = 0x0f
        unsupported_group_type = 0x10
        insufficient_resources = 0x11
        application_begin = 0x80
        application_end = 0x9f
        write_request_rejected = 0xfc
        cccd_improperly_configured = 0xfd
        procedure_already_in_progress = 0xfe
        out_of_range = 0xff
        vendor_extension_begin = 0x200
        unknown = 0xffff
    }
    class att_op_code["op_code : uint8_t"] {
        <<enumeration>>
        invalid = 0x00
        error_response = 0x01
        mtu_exchange_request = 0x02
        mtu_exchange_response = 0x03
        find_information_request = 0x04
        find_information_response = 0x05
        find_by_type_value_request = 0x06
        find_by_type_value_response = 0x07
        read_by_type_request = 0x08
        read_by_type_response = 0x09
        read_request = 0x0a
        read_response = 0x0b
        read_blob_request = 0x0c
        read_blob_response = 0x0d
        read_multiple_request = 0x0e
        read_multiple_response = 0x0f
        read_by_group_type_request = 0x10
        read_by_group_type_response = 0x11
        write_request = 0x12
        write_response = 0x13
        write_command = 0x52
        write_signed_command = 0xd2
        write_prepare_request = 0x16
        write_prepare_response = 0x17
        write_execute_request = 0x18
        write_execute_response = 0x19
        handle_value_notification = 0x1b
        handle_value_indication = 0x1d
        handle_value_confirmation = 0x1e
        write_execute_cancel = 0xff
    }
    class att_uuid["uuid"] {
        <<struct>>
        +base : boost::uuids::uuid const$
        +base_offset : size_t const$
        +conversion_length : size_t const = 37$
        +uuid()
        +uuid(boost::uuids::uuid const&)
        +uuid(uint32_t uuid_32) «explicit»
        +uuid(gatt::attribute_type)
        +uuid(gatt::descriptor_type)
        +uuid(gatt::characteristic_type)
        +uuid(gatt::service_type)
        +uuid(gatt::units_type)
        +is_ble() bool
        +get_u16() uint16_t
        +get_u32() uint32_t
        +reverse() uuid
        +to_chars(char*, char*) std::to_chars_result
    }
    class att_error_response["error_response"] {
        <<struct>>
        +op_code : op_code
        +op_code_requested : op_code
        +attribute_handle : uint16_t
        +error : error_code
    }
    class att_exchange_mtu_request["exchange_mtu_request"] {
        <<struct>>
        +op_code : op_code
        +client_rx_mtu : uint16_t
    }
    class att_exchange_mtu_response["exchange_mtu_response"] {
        <<struct>>
        +op_code : op_code
        +server_rx_mtu : uint16_t
    }
    class att_find_information_request["find_information_request"] {
        <<struct>>
        +op_code : op_code
        +handle_start : uint16_t
        +handle_end : uint16_t
    }
    class att_find_information_response["find_information_response"] {
        <<struct>>
        +op_code : op_code
        +format : format
        +data : void const∗
        +data_length : length_t
    }
    class att_find_information_response_format["find_information_response::format : uint8_t"] {
        <<enumeration>>
        uuid_16 = 0x01
        uuid_128 = 0x02
    }
    class att_find_by_type_value_request["find_by_type_value_request"] {
        <<struct>>
        +op_code : op_code
        +handle_start : uint16_t
        +handle_end : uint16_t
        +attribute_type : uint16_t
        +data : void const∗
        +data_length : length_t
    }
    class att_find_by_type_value_response["find_by_type_value_response"] {
        <<struct>>
        +op_code : op_code
        +data : void const∗
        +data_length : length_t
    }
    class att_read_by_type_request["read_by_type_request"] {
        <<struct>>
        +op_code : op_code
        +handle_start : uint16_t
        +handle_end : uint16_t
        +attribute_type : uint16_t
    }
    class att_read_request["read_request"] {
        <<struct>>
        +op_code : op_code
        +handle : uint16_t
    }
    class att_read_response["read_response"] {
        <<struct>>
        +op_code : op_code
        +data : void const∗
        +data_length : length_t
    }
    class att_read_blob_request["read_blob_request"] {
        <<struct>>
        +op_code : op_code
        +handle : uint16_t
        +offset : uint16_t
    }
    class att_read_blob_response["read_blob_response"] {
        <<struct>>
        +op_code : op_code
        +data : void const∗
        +data_length : length_t
    }
    class att_read_multiple_request["read_multiple_request"] {
        <<struct>>
        +op_code : op_code
        +data : void const∗
        +data_length : length_t
    }
    class att_read_multiple_response["read_multiple_response"] {
        <<struct>>
        +op_code : op_code
        +data : void const∗
        +data_length : length_t
    }
    class att_read_by_group_type_request["read_by_group_type_request"] {
        <<struct>>
        +op_code : op_code
        +handle_start : uint16_t
        +handle_end : uint16_t
        +attribute_type : uint16_t
    }
    class att_read_by_group_type_response["read_by_group_type_response"] {
        <<struct>>
        +op_code : op_code
        +length : uint8_t
        +data : void const∗
        +data_length : length_t
    }
    class att_write_request["write_request"] {
        <<struct>>
        +op_code : op_code
        +handle : uint16_t
        +data : void const∗
        +data_length : length_t
    }
    class att_write_response["write_response"] {
        <<struct>>
        +op_code : op_code
    }
    class att_write_command["write_command"] {
        <<struct>>
        +op_code : op_code
        +handle : uint16_t
        +data : void const∗
        +data_length : length_t
    }
    class att_write_signed_command["write_signed_command"] {
        <<struct>>
        +op_code : op_code
        +handle : uint16_t
        +data : void const∗
        +data_length : length_t
        +signature : void const∗
        +signature_length : length_t
    }
    class att_write_prepare_request["write_prepare_request"] {
        <<struct>>
        +op_code : op_code
        +handle : uint16_t
        +offset : uint16_t
        +data : void const∗
        +data_length : length_t
    }
    class att_write_prepare_response["write_prepare_response"] {
        <<struct>>
        +op_code : op_code
        +handle : uint16_t
        +offset : uint16_t
        +data : void const∗
        +data_length : length_t
    }
    class att_write_execute_request["write_execute_request"] {
        <<struct>>
        +op_code : op_code
        +flags : flags
    }
    class att_write_execute_request_flags["write_execute_request::flags : uint8_t"] {
        <<enumeration>>
        cancel = 0x00
        commit = 0x01
    }
    class att_write_execute_response["write_execute_response"] {
        <<struct>>
        +op_code : op_code
    }
    class att_handle_value_notification["handle_value_notification"] {
        <<struct>>
        +op_code : op_code
        +handle : uint16_t
        +data : void const∗
        +data_length : length_t
    }
    class att_handle_value_indication["handle_value_indication"] {
        <<struct>>
        +op_code : op_code
        +handle : uint16_t
        +data : void const∗
        +data_length : length_t
    }
    class att_handle_value_confirmation["handle_value_confirmation"] {
        <<struct>>
        +op_code : op_code
    }
}
namespace ble_hci {
    class hci_error_code["error_code : uint8_t"] {
        <<enumeration>>
        success = 0x00
        unknown_hci_command = 0x01
        unknown_connection_identifier = 0x02
        hardware_failure = 0x03
        page_timeout = 0x04
        authentication_failure = 0x05
        ...
        remote_user_terminated_connection = 0x13
        ...
        operation_cancelled_by_host = 0x44
        packet_too_long = 0x45
        too_late = 0x46
        too_early = 0x47
        insufficient_channels = 0x48
        ‥ 73 values total ‥
    }
}
namespace ble_common {
    class common_memory_type["memory_type : uint8_t"] {
        <<enumeration>>
        invalid = 0
        gatt_queued_writes = 1
    }
    class common_event_observer["event_observer"] {
        +~event_observer()*
        +memory_request(conn_handle, memory_type, size_t length, uint16_t alignment)
        +memory_release(conn_handle, memory_type, void* address, size_t length)
        ‥ default replies with no memory: the application handles queued writes ‥
    }
}

ext_boost_uuid <|-- att_uuid
att_find_information_response -- att_find_information_response_format : nested
att_write_execute_request -- att_write_execute_request_flags : nested
att_error_response --> att_op_code
att_error_response --> att_error_code
common_event_observer ..> common_memory_type

classDef external fill:#eeeeee,stroke:#999999,color:#666666
cssClass "ext_boost_uuid" external
```
