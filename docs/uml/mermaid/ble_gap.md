# ble::gap and ble::gap::security

Conventions: deleted copy/move constructors and assignment operators are omitted (unless tagged `copyable`, every class is non-copyable); long parameter lists are elided as `(...)`; very large enums show a sample of values plus a count; `‹ ›` stands for C++ template angle brackets and `∗` for a trailing pointer; grey boxes are types from outside `ble/`.

```mermaid
classDiagram
namespace external {
    class ext_less_than_comparable["boost::less_than_comparable‹T›"] {
        <<external>>
    }
}
namespace ble_gap {
    class gap_flags["flags : uint8_t"] {
        <<enumeration>>
        limited_discovery = 0x01
        general_discovery = 0x02
        br_edr_not_supported = 0x04
        le_br_edr_controller = 0x08
        le_br_edr_host = 0x10
        le_limited_discovery = 0x05
        le_general_discovery = 0x06
    }
    class gap_type["type : uint8_t"] {
        <<enumeration>>
        flags = 0x01
        uuid_service_16_incomplete = 0x02
        uuid_service_16_complete = 0x03
        ...
        local_name_short = 0x08
        local_name_complete = 0x09
        tx_power_level = 0x0A
        ...
        appearance = 0x19
        ...
        manufacturer_specific_data = 0xFF
        ‥ 45 values total ‥
    }
    class gap_phy_layer_parameters["phy_layer_parameters : uint8_t"] {
        <<enumeration>>
        automatic = 0
        rate_1_Mbps = 1
        rate_2_Mbps = 2
        coded = 4
    }
    class gap_le_role["le_role : uint8_t"] {
        <<enumeration>>
        peripheral_only = 0x00
        central_only = 0x01
        peripheral_preferred = 0x02
        central_preferred = 0x03
    }
    class gap_connection_role["connection_role : uint8_t"] {
        <<enumeration>>
        any
        peripheral
        central
    }
    class gap_timeout_reason["timeout_reason : uint8_t"] {
        <<enumeration>>
        advertising = 0
        scanning = 1
        connection = 2
        authenticated_payload = 3
    }
    class gap_address["address"] {
        <<struct · copyable>>
        +octet_length : size_t const = 6$
        +length : size_t const = 7$
        +chars_length : size_t const = 18$
        +type : type
        +octets : std::array‹uint8_t, 6›
        +address()
        +address(std::array‹uint8_t, 6› const&, type)
        +address(uint8_t const*, uint8_t addr_type)
        +operator==(address const&) : bool
        +operator!=(address const&) : bool
        +is_valid() bool
        +to_chars(char* begin, char* end) std::to_chars_result
    }
    class gap_address_type["address::type : uint8_t"] {
        <<enumeration>>
        public_device = 0x00
        random_static = 0x01
        random_private_resolvable = 0x02
        random_private_non_resolvable = 0x03
        anonymous = 0x7F
    }
    class gap_address_table["address_table‹N, time_type›"] {
        -entries_ : std::array‹entry, N›
        -count_ : size_t
        +insert(address const&, time_type now) bool
        +find(address const&) entry const∗
        +clear()
        +size() size_t
        +capacity() size_t$
        +begin() entry const∗
        +end() entry const∗
        -find_entry(address const&) entry∗
        -least_recent(time_type now) entry∗
    }
    class gap_address_table_entry["address_table::entry"] {
        <<struct · copyable>>
        +address : address
        +time : time_type
    }
    class gap_connection_parameters["connection_parameters"] {
        <<struct · copyable>>
        +unspecified_interval : uint16_t const = 0xffff$
        +interval_min : uint16_t
        +interval_max : uint16_t
        +slave_latency : uint16_t
        +supervision_timeout : uint16_t
        +connection_parameters()
        +connection_parameters(min, max, latency, timeout)
    }
    class gap_scan_parameters["scan_parameters"] {
        <<struct · copy-constructible>>
        +interval_minimum : uint16_t const = 0x0004$
        +interval_maximum : uint16_t const = 0xFFFF$
        +window_minimum : uint16_t const = 0x0004$
        +interval : uint16_t const
        +window : uint16_t const
        +interval_msec(uint32_t msec) uint16_t$
        +scan_parameters()
        +scan_parameters(uint16_t interval, uint16_t window)
        ‥ clamps the interval to its range, the window from window_minimum to the interval ‥
    }
    class gap_ltv_data["ltv_data"] {
        <<struct>>
        +offset_length : uint8_t = 0$
        +offset_type : uint8_t = 1$
        +offset_data : uint8_t = 2$
        +ltv_pointer : uint8_t const* const
        +ltv_data(void const* ltv)
        +length() att::length_t
        +type() gap::type
        +data() void const∗
        +begin() uint8_t const∗
        +end() uint8_t const∗
    }
    class gap_advertising_data["advertising_data"] {
        +max_length : att::length_t const = 31$
        -data_ : container
        -index_ : container::iterator
        +advertising_data()
        +advertising_data(void const*, att::length_t)
        +push_back(uint8_t)
        +push_back(ltv_data const&)
        +size() size_t
        +capacity() size_t
        +begin() iterator
        +end() iterator
        +end_pointer() uint8_t∗
        +data() uint8_t∗
    }
    class gap_advertising_data_container["advertising_data::container"] {
        <<typedef>>
        std::array‹uint8_t, max_length›
    }
    class gap_advertising_data_iterator["advertising_data::iterator"] {
        <<copyable>>
        -ltv_pointer : uint8_t const∗
        -end_pointer : uint8_t const∗
        +iterator(void const* ltv, void const* ltv_end)
        +operator++() : iterator&
        +operator==(iterator const&) : bool
        +operator!=(iterator const&) : bool
        +operator‹(iterator const&) : bool
        +operator*() : ltv_data
        -end_if_not_valid()
        ‥ stops at the end of the data or a malformed entry ‥
    }
    class gap_advertising["advertising"] {
        <<abstract>>
        +interval_unspecified : uint16_t const = 0xFFFF$
        +interval_minimum : uint16_t const = 0x0020$
        +interval_maximum : uint16_t const = 0x4000$
        +data : advertising_data
        +interval : uint16_t
        +interval_msec(uint32_t) uint16_t$
        +advertising(uint16_t interval = interval_unspecified) «explicit»
        +start() std::errc*
        +stop() std::errc*
    }
    class gap_scanning["scanning"] {
        <<abstract>>
        +response_max_length : att::length_t const = 31$
        +scan_parameters : scan_parameters
        +scanning(scan_parameters const&)
        +start() std::errc*
        +resume() std::errc*
        +stop() std::errc*
        +connect(address const&, connection_parameters const&) std::errc*
    }
    class gap_operations["operations"] {
        <<interface>>
        +connect(address const&, connection_parameters const&) status*
        +connect_cancel() status*
        +disconnect(conn_handle, hci::error_code reason) status*
        +connection_parameter_update_request(conn_handle, connection_parameters const&) status*
        +link_layer_length_update_request(...) status*
        +phy_update_request(conn_handle, phy_layer_parameters rx, phy_layer_parameters tx) status*
        +connection_secure(conn_handle) status*
        +pairing_request(conn_handle, bool create_bond, security::pairing_request const&) status*
        +pairing_response(conn_handle, bool create_bond, security::pairing_response const&) status*
        +security_authentication_key_response(conn_handle, uint8_t key_type, uint8_t const* key_data) status*
        +pairing_dhkey_response(conn_handle, security::dhkey const&) status*
    }
    class gap_operations_status["operations::status"] {
        <<enumeration>>
        success = 0
        invalid_connection
        invalid_parameter
        invalid_state
        smp_timeout
        no_authentication_resource
        busy
        no_ble_slots
        storage_full
        unimplemented
        unknown_error
    }
    class gap_event_observer["event_observer"] {
        -hook : list_hook_type
        +connect(conn_handle, address const&, uint8_t peer_address_id)
        +disconnect(conn_handle, hci::error_code)
        +timeout_expiration(conn_handle, timeout_reason)
        +connection_parameter_update(conn_handle, connection_parameters const&)
        +connection_parameter_update_request(conn_handle, connection_parameters const&)
        +phy_update_request(conn_handle, phy_layer_parameters rx, phy_layer_parameters tx)
        +phy_update(conn_handle, hci::error_code, phy_layer_parameters rx, phy_layer_parameters tx)
        +link_layer_update_request(...)
        +link_layer_update(...)
        +security_request(conn_handle, bool bonding, security::authentication_required const&)
        +security_pairing_request(conn_handle, bool bonding, security::pairing_request const&)
        +security_authentication_key_request(conn_handle, uint8_t key_type)
        +security_information_request(conn_handle, security::key_distribution const&, security::master_id const&, address const&)
        +security_passkey_display(conn_handle, security::pass_key const&, bool match_request)
        +security_key_pressed(conn_handle, security::passkey_event)
        +security_DH_key_calculation_request(conn_handle, security::pubk const&, bool oob_required)
        +security_authentication_status(...)
        +connection_security_update(conn_handle, uint8_t mode, uint8_t level, uint8_t key_size)
        +rssi_update(conn_handle, int8_t rssi_dBm)
        +advertising_report(...)
        +scan_report_request(conn_handle, address const&, int8_t rssi_dBm)
    }
    class gap_event_observable["event_observable"] {
        -observer_list : list_type
        +attach(event_observer&) bool
        +attach_first(event_observer&) bool
        +detach(event_observer&) bool
        +for_each‹notify_func_type›(notify_func_type&&)
    }
    class gap_event_logger["event_logger"] {
        +log_level : logger::level
        +event_logger()
        +event_logger(logger::level)
        ‥ overrides every event_observer callback but advertising_report ‥
    }
    class gap_connection["connection"] {
        -handle_ : uint16_t
        -operations_ : operations&
        -connection_parameters_ : connection_parameters
        -negotiation_state_ : negotiation_state
        +connection(operations&) «explicit»
        +connection(operations&, connection_parameters const&)
        +operations() operations&
        +get_connection_handle() uint16_t
        +get_role() connection_role
        +is_connected() bool
        +get_connection_parameters() connection_parameters const&
        +set_connection_parameters(connection_parameters const&)
        +get_negotiation_state() negotiation_state&
        #set_handle(uint16_t)
        #connect(conn_handle, address const&, uint8_t) «override»
        #disconnect(conn_handle, hci::error_code) «override»
        #phy_update_request(...) «override»
        #link_layer_update_request(...) «override»
        #connection_parameter_update_request(conn_handle, connection_parameters const&) «override»
    }
    class gap_negotiation_state["connection::negotiation_state"] {
        -gatt_mtu_exchange_pending_ : bool
        -gap_connection_parameters_update_pending_ : bool
        -link_layer_update_pending_ : bool
        -phy_layer_update_pending_ : bool
        -completion_notification_ : completion_notify∗
        +is_any_update_pending() bool
        +clear_all_pending()
        +is_gatt_mtu_exchange_pending() bool
        +is_gap_connection_parameters_pending() bool
        +is_link_layer_update_pending() bool
        +is_phy_layer_update_pending() bool
        +set_gatt_mtu_exchange_pending(bool)
        +set_gap_connection_parameters_pending(bool)
        +set_link_layer_update_pending(bool)
        +set_phy_layer_update_pending(bool)
        +set_completion_notification(completion_notify*)
        #set_pending(bool& pending_flag, bool is_pending, char const* name)
        #timer_start()
        #timer_stop()
    }
    class gap_negotiation_completion_notify["negotiation_state::completion_notify"] {
        <<interface>>
        +notify(reason)*
    }
    class gap_negotiation_completion_reason["completion_notify::reason"] {
        <<enumeration>>
        complete
        timeout
    }
    class gap_peripheral_connection["peripheral_connection"] {
        -advertising_ : advertising&
        +peripheral_connection(operations&, advertising&)
        +peripheral_connection(operations&, advertising&, connection_parameters const&)
        +advertising() advertising&
        #disconnect(...) «override» : restarts advertising
        +get_role() «override»
    }
    class gap_central_connection["central_connection"] {
        -scanning_ : scanning&
        +central_connection(operations&, scanning&, connection_parameters const&)
        +scanning() scanning&
        #disconnect(...) «override» : restarts scanning
        #timeout_expiration(...) «override» : restarts scanning
        +get_role() «override»
    }
}
namespace ble_gap_security {
    class sec_pairing_failure["pairing_failure : uint8_t"] {
        <<enumeration>>
        success = 0x00
        passkey_entry_failed = 0x01
        oob_not_available = 0x02
        authentication_requirements = 0x03
        confirm_value_failed = 0x04
        pairing_not_supported = 0x05
        encryption_key_size = 0x06
        command_not_supported = 0x07
        unspecified_reason = 0x08
        repeated_attempts = 0x09
        invalid_parameters = 0x0a
        dhkey_check_failed = 0x0b
        numeric_comparison = 0x0c
        br_edr_pairing_in_progress = 0x0d
        br_edr_key_deriv_denied = 0x0e
        vendor_specific_begin = 0x80
        timeout = 0x81
        pdu_invalid = 0x82
        failure_unknown = 0xff
    }
    class sec_authentication_required["authentication_required"] {
        <<struct>>
        +mitm : bool
        +lesc : bool
        +keypress : bool
        +ct2 : bool
    }
    class sec_key_distribution["key_distribution"] {
        <<struct>>
        +enc_key : bool
        +id_key : bool
        +sign_key : bool
        +link_key : bool
    }
    class sec_io_capabilities["io_capabilities : uint8_t"] {
        <<enumeration>>
        display_only = 0
        display_yesno = 1
        keyboard_only = 2
        no_input_no_output = 3
        keyboard_display = 4
    }
    class sec_oob_data_flags["oob_data_flags"] {
        <<enumeration>>
        auth_not_present = 0
        auth_present = 1
    }
    class sec_passkey_event["passkey_event : uint8_t"] {
        <<enumeration>>
        entry_started = 0
        digit_entered = 1
        digit_erased = 2
        cleared = 3
        entry_completed = 4
    }
    class sec_pairing_request["pairing_request"] {
        <<struct>>
        +io_caps : io_capabilities
        +oob : oob_data_flags
        +auth_required : authentication_required
        +encryption_key_size_min : uint8_t
        +encryption_key_size_max : uint8_t
        +initiator_key_distribution : key_distribution
        +responder_key_distribution : key_distribution
    }
    class sec_pairing_response["pairing_response"] {
        <<typedef>>
        = pairing_request
    }
    class sec_oob_flags["oob_flags : uint8_t"] {
        <<enumeration>>
        oob_data_present = 0x01
        le_supported = 0x02
        simultaneous_le_bdr = 0x04
        address_type_random = 0x08
    }
    class sec_master_id["master_id"] {
        <<struct>>
        +ediv : uint16_t
        +rand : std::array‹uint8_t, 8›
    }
    class sec_key_types["key types"] {
        <<typedef>>
        stk = std::array‹uint8_t, 16›
        ltk = std::array‹uint8_t, 16›
        irk = std::array‹uint8_t, 16›
        csrk = std::array‹uint8_t, 8›
        dhkey = std::array‹uint8_t, 32›
        pubk = std::array‹uint8_t, 64›
        pass_key = std::array‹uint8_t, 6›
    }
}

gap_address -- gap_address_type : nested
gap_address_table -- gap_address_table_entry : nested
gap_address_table_entry *-- gap_address
gap_advertising_data -- gap_advertising_data_iterator : nested
gap_advertising_data -- gap_advertising_data_container : nested
ext_less_than_comparable <|-- gap_advertising_data_iterator
gap_advertising_data_iterator ..> gap_ltv_data : yields
gap_ltv_data ..> gap_type
gap_advertising *-- gap_advertising_data
gap_scanning *-- gap_scan_parameters
gap_scanning ..> gap_address
gap_operations -- gap_operations_status : nested
gap_operations ..> gap_connection_parameters
gap_operations ..> sec_pairing_request
gap_event_observer ..> gap_timeout_reason
gap_event_observer ..> gap_phy_layer_parameters
gap_event_observable o-- "*" gap_event_observer : observer_list
gap_event_observer <|-- gap_event_logger
gap_event_observer <|-- gap_connection
gap_connection -- gap_negotiation_state : nested
gap_negotiation_state -- gap_negotiation_completion_notify : nested
gap_negotiation_completion_notify -- gap_negotiation_completion_reason : nested
gap_connection *-- gap_connection_parameters
gap_connection --> gap_operations : operations_
gap_negotiation_state --> "0..1" gap_negotiation_completion_notify
gap_connection <|-- gap_peripheral_connection
gap_connection <|-- gap_central_connection
gap_connection ..> gap_connection_role
gap_peripheral_connection --> gap_advertising : advertising_
gap_central_connection --> gap_scanning : scanning_
sec_pairing_request *-- sec_authentication_required
sec_pairing_request *-- "2" sec_key_distribution
sec_pairing_request --> sec_io_capabilities
sec_pairing_request --> sec_oob_data_flags
sec_pairing_response ..> sec_pairing_request : alias

classDef external fill:#eeeeee,stroke:#999999,color:#666666
cssClass "ext_less_than_comparable" external
```
