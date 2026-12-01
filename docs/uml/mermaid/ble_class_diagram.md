# ble/ class diagram (all namespaces)

Every class and data type under `ble/` and `ble/service/`. This diagram is large; the per-area views listed in README.md are easier to read. Conventions: deleted copy/move constructors and assignment operators are omitted (unless tagged `copyable`, every class is non-copyable); long parameter lists are elided as `(...)`; very large enums show a sample of values plus a count; `‹ ›` stands for C++ template angle brackets and `∗` for a trailing pointer; grey boxes are types from outside `ble/`.

```mermaid
classDiagram
namespace external {
class ext_boost_uuid["boost::uuids::uuid"] {
<<external>>
}
class ext_intrusive_list["boost::intrusive::list‹T›"] {
<<external>>
}
class ext_less_than_comparable["boost::less_than_comparable‹T›"] {
<<external>>
}
class ext_gregorian["utility::gregorian"] {
<<external>>
}
class ext_ble_gap_addr_t["::ble_gap_addr_t"] {
<<struct · external>>
}
class ext_ble_gap_scan_params_t["::ble_gap_scan_params_t"] {
<<struct · external>>
}
class ext_ble_gap_adv_params_t["::ble_gap_adv_params_t"] {
<<struct · external>>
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
excryption_required = 0x04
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
}
class att_uuid["uuid"] {
<<struct>>
+base : boost::uuids::uuid const$
+base_offset : size_t const$
+conversion_length : size_t const = 37$
+uuid()
+uuid(boost::uuids::uuid const&)
+uuid(uint32_t uuid_32)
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
Operation_Cancelled_by_Host = 0x44
‥ 69 values total ‥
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
}
}
namespace ble {
class ble_stack["stack"] {
<<abstract>>
#constraints_ : constraints
+init(unsigned peripheral_count, unsigned central_count) std::errc*
+set_mtu_max_size(att::length_t) std::errc*
+enable() std::errc*
+disable() std::errc*
+is_enabled() bool*
+get_version() version*
+get_constraints() constraints const&
}
class ble_stack_constraints["stack::constraints"] {
<<struct>>
+att_mtu_maximum_length : att::length_t
}
class ble_stack_version["stack::version"] {
<<struct>>
+link_layer_version : uint8_t
+company_id : uint16_t
+vendor_specific : std::array‹uint32_t, 2›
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
class gap_phy_layer_parameters["phy_layer_parameters"] {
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
<<struct>>
+octet_length : size_t const = 6$
+length : size_t const = 7$
+type : type const
+octets : std::array‹uint8_t, 6› const
+address(std::array‹uint8_t, 6› const&, type)
+address(uint8_t const*, uint8_t addr_type)
-msbyte(uint8_t) uint8_t
}
class gap_address_type["address::type : uint8_t"] {
<<enumeration>>
public_device = 0x00
random_static = 0x01
random_private_resolvable = 0x02
random_private_non_resolvable = 0x03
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
<<struct · copyable>>
+interval_minimum : uint16_t const = 0x0004$
+interval_maximum : uint16_t const = 0xFFFF$
+interval : uint16_t const
+window : uint16_t const
+interval_msec(uint32_t) uint16_t$
+scan_parameters()
+scan_parameters(uint16_t interval, uint16_t window)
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
+operator++() : iterator&
+operator==(iterator const&) : bool
+operator‹(iterator const&) : bool
+operator*() : ltv_data
}
class gap_advertising["advertising"] {
<<abstract>>
+interval_unspecified : uint16_t const = 0xFFFF$
+data : advertising_data
+interval : uint16_t
+interval_msec(uint32_t) uint16_t$
+advertising(uint16_t interval)
+start()*
+stop()*
}
class gap_scanning["scanning"] {
<<abstract>>
+repsonse_max_length : att::length_t const = 31$
+scan_parameters : scan_parameters
+scanning(scan_parameters const&)
+start() std::errc*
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
+pairing_request(conn_handle, bool create_bond, security::pairing_request const&) status*
+pairing_response(conn_handle, bool create_bond, security::pairing_response const&) status*
+security_authentication_key_response(conn_handle, uint8_t key_type, uint8_t* key_data) status*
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
‥ overrides every event_observer callback ‥
}
class gap_connection["connection"] {
-handle_ : uint16_t
-mtu_size_ : att::length_t
-operations_ : operations&
-connection_parameters_ : connection_parameters
-negotiation_state_ : negotiation_state
+connection(operations&)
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
#set_pending_state_update(bool)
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
namespace ble_gatt {
class gatt_attribute_type["attribute_type : uint16_t"] {
<<enumeration>>
undefined = 0x0000
primary_service = 0x2800
secondary_service = 0x2801
include = 0x2802
characteristic = 0x2803
characteristic_extended_properties = 0x2900
characteristic_user_description [cud] = 0x2901
client_characteristic_configuration [cccd] = 0x2902
server_characteristic_configuration [sccd] = 0x2903
characteristic_presentation_format [cpfd] = 0x2904
characteristic_aggregate_format = 0x2905
}
class gatt_descriptor_type["descriptor_type : uint16_t"] {
<<enumeration>>
characteristic_extended_properties = 0x2900
characteristic_user_description = 0x2901
client_characteristic_configuration = 0x2902
...
cooking_trigger_setting = 0x2917
‥ 27 values; generated from Bluetooth SIG YAML ‥
}
class gatt_service_type["service_type : uint16_t"] {
<<enumeration>>
generic_access = 0x1800
generic_attribute = 0x1801
...
device_information = 0x180A
battery_service = 0x180F
...
tire_pressure_monitoring_system = 0x1860
‥ 76 values; generated from Bluetooth SIG YAML ‥
}
class gatt_characteristic_type["characteristic_type : uint16_t"] {
<<enumeration>>
device_name = 0x2A00
appearance = 0x2A01
...
ppcp = 0x2A04
service_changed = 0x2A05
...
battery_level = 0x2A19
...
‥ 532 values; generated from Bluetooth SIG YAML ‥
}
class gatt_units_type["units_type : uint16_t"] {
<<enumeration>>
...
volt = 0x2728
ohm = 0x272A
...
‥ 128 values; generated from Bluetooth SIG YAML ‥
}
class gatt_format["format"] {
<<enumeration>>
rfu = 0x00
boolean = 0x01
...
utf8s = 0x19
utf16s = 0x1A
opaque_struct = 0x1B
medasn1 = 0x1C
‥ 29 values ‥
}
class gatt_appearance["appearance : uint16_t"] {
<<enumeration>>
unknown = 0
generic_phone = 64
generic_computer = 128
generic_watch = 192
...
generic_environmental_sensor = 5696
‥ 60 values total ‥
}
class gatt_properties["properties"] {
<<struct · copyable>>
+conversion_length : size_t const = 17$
+bits : uint8_t
+bits_ext : uint8_t
+properties()
+properties(uint16_t props)
+set(uint16_t)
+get() uint16_t
+is_writable() bool
+is_readable() bool
+is_read_write() bool
+to_chars(char*, char*) std::to_chars_result
}
class gatt_properties_bits["properties::‹anonymous› : uint16_t"] {
<<enumeration>>
none = 0x0000
broadcast = 0x0001
read = 0x0002
write_without_response = 0x0004
write = 0x0008
read_write = 0x000A
notify = 0x0010
indicate = 0x0020
write_with_signature = 0x0040
extended = 0x0080
write_reliable = 0x0100
write_aux = 0x0200
}
class gatt_declaration["declaration"] {
<<struct · copyable>>
+conversion_length : size_t const$
+properties : properties
+handle : uint16_t
+attribute_type : attribute_type
+declaration(attribute_type, uint16_t props)
+to_chars(char*, char*) std::to_chars_result
}
class gatt_attribute["attribute"] {
<<struct>>
+decl : declaration
+hook : list_hook_type
+attribute(attribute_type, uint16_t prop_bits)
+write(att::op_code, att::length_t offset, att::length_t length, void const*) att::length_t
+data_pointer() void const∗
+data_length() att::length_t
+data_length_max() att::length_t
+data_length_is_variable() bool
}
class gatt_attribute_list_type["attribute::list_type"] {
<<typedef>>
boost::intrusive::list‹attribute, member_hook‹&attribute::hook»
}
class gatt_characteristic["characteristic"] {
<<struct>>
+uuid : att::uuid
+value_handle : uint16_t
+descriptor_list : list_type
-service_ : service∗
+characteristic()
+characteristic(att::uuid const&, uint16_t prop_bits)
+characteristic(uint32_t uuid_32, uint16_t prop_bits)
+characteristic(characteristic_type, uint16_t prop_bits)
+service() service∗
+descriptor_add(descriptor_base&)
+find_attribute(uint16_t handle) attribute∗
+handle_range() att::handle_range
}
class gatt_descriptor_base["descriptor_base"] {
<<struct>>
+characteristic_ptr : characteristic∗
+descriptor_base()
+descriptor_base(characteristic&, attribute_type, uint16_t property_bits)
}
class gatt_cud["cud"] {
<<struct>>
+user_string_ptr : char const* const
+user_string_length : att::length_t const
+cud(characteristic&, char const*, att::length_t)
+data_pointer() «override»
+data_length() «override»
}
class gatt_cpfd["cpfd"] {
<<struct>>
+format : format const
+exponent : int8_t const
+units : units_type const
+name_space : uint8_t const
+description : uint16_t const
+cpfd(characteristic&, format, int8_t exponent, units_type, uint8_t name_space, uint16_t description)
+cpfd(characteristic&, format, units_type)
}
class gatt_cccd["cccd"] {
<<struct>>
+notification_enable : uint16_t const = 0x01$
+indication_enable : uint16_t const = 0x02$
+configuration_bits : uint16_t
+cccd(characteristic&)
+notifications_enabled() bool
+indications_enabled() bool
+data_pointer() «override»
+data_length() «override»
}
class gatt_sccd["sccd"] {
<<struct>>
+broadcasts_enable : uint16_t const = 0x01$
+configuration_bits : uint16_t
+sccd(characteristic&)
+broadcasts_enabled() bool
+data_pointer() «override»
+data_length() «override»
}
class gatt_descriptor_aliases["descriptor aliases"] {
<<typedef>>
characteristic_user_descriptor = cud
characteristic_presentation_format_descriptor = cpfd
client_characteristic_configuration_descriptor = cccd
server_characteristic_configuration_descriptor = sccd
}
class gatt_service["service"] {
+decl : declaration
+uuid : att::uuid
+end_handle : uint16_t
+characteristic_list : attribute::list_type
+hook : list_hook_type
-connectable_ : profile::connectable∗
+service()
+service(att::uuid, attribute_type)
+service(uint32_t, attribute_type)
+service(service_type, attribute_type)
+connectable() profile::connectable∗
+characteristic_add(characteristic&)
+find_attribute(uint16_t handle) attribute∗
+find_characteristic(att::uuid const&) characteristic∗
}
class gatt_service_include["service_include"] {
+decl : declaration
+service_ptr : service∗
+characteristic_begin_ptr : characteristic∗
+characteristic_last_ptr : characteristic∗
+service_include()
+service_include(service&, characteristic& begin, characteristic& last)
}
class gatt_service_list_type["service_list_type"] {
<<typedef>>
boost::intrusive::list‹service, member_hook‹&service::hook»
}
class gatt_service_container["service_container"] {
-characteristic_sentinel : attribute::list_type
+find_service(att::uuid const&) service∗
+find_service(service_type) service∗
+find_service_by_handle(uint16_t) service∗
+service_handle_range(service const&) att::handle_range
+find_attribute(uint16_t handle) attribute∗
+find_characteristic(uint16_t handle) characteristic∗
+find_characteristic(att::uuid const&) characteristic∗
+find_characteristic(characteristic_type) characteristic∗
+discovery_begin() discovery_iterator
+discovery_end() discovery_iterator
+next_open_characteristic(discovery_iterator) discovery_iterator
}
class gatt_discovery_iterator["service_container::discovery_iterator"] {
<<copyable>>
+service_container : service_container∗
+service_iterator : service_container::iterator
+characteristic_iterator : attribute::list_type::iterator
+operator++() / operator--()
+operator==() / operator!=()
+operator*() : iterator_node
+operator-›() : arrow_proxy
+print(logger::level)
+increment()
+decrement()
+handle_range() att::handle_range
}
class gatt_arrow_proxy["discovery_iterator::arrow_proxy"] {
<<struct>>
+node : iterator_node
+operator-›() : iterator_node const∗
}
class gatt_iterator_node["discovery_iterator::iterator_node"] {
<<struct>>
+service : service&
+characteristic : characteristic&
}
}
namespace ble_profile {
class prof_connectable_accessor["connectable_accessor"] {
-connectable_ : connectable∗
+get_connectable() connectable∗
+set_connectable(connectable*)
}
class prof_connectable["connectable"] {
<<struct>>
+stack : ble::stack&
+gap : gap::connection&
+gatts : gatts
+gattc : gattc
+service_builder_completion : gattc::service_builder::completion_notify∗
+service_container : gatt::service_container
-priv_hook_ : list_hook_type
+connectable(stack&, gap::connection&, gatts::event_observer&, gatts::operations&, gattc::event_observer&, gattc::operations&, gattc::service_builder&)
+connectable(stack&, gap::connection&, gatts::event_observer&, gatts::operations&)
+connectable(stack&, gap::connection&, gattc::event_observer&, gattc::operations&, gattc::service_builder&)
+service_add(gatt::service&)
+is_linked() bool
+unlink()
}
class prof_connectable_gatts["connectable::gatts"] {
<<struct>>
+event_observer : gatts::event_observer* const
+operations : gatts::operations* const
}
class prof_connectable_gattc["connectable::gattc"] {
<<struct>>
+event_observer : gattc::event_observer* const
+operations : gattc::operations* const
+service_builder : gattc::service_builder* const
}
class prof_connectable_container["connectable::container"] {
+attach(connectable&) bool
+detach(connectable&) bool
+notify‹notify_func_type›(notify_func_type&&)
}
class prof_peripheral["peripheral"] {
-advertising_ : gap::advertising&
+peripheral(stack&, gap::peripheral_connection&, ...)
+advertising() gap::advertising&
}
class prof_central["central"] {
-scanning_ : gap::scanning&
+central(stack&, gap::central_connection&, ...)
+scanning() gap::scanning&
}
}
namespace ble_gatts {
class gatts_event_observer["event_observer"] {
+write(conn_handle, attr_handle, att::op_code, bool auth_required, offset, length, void const*)
+write_cancel(...)
+read_authorization_request(conn_handle, attr_handle, att::length_t offset)
+write_authorization_request(...)
+service_change_confirmation(conn_handle)
+handle_value_confirmation(conn_handle, attr_handle)
+exchange_mtu_request(conn_handle, att::length_t client_rx_mtu_size)
+timeout(conn_handle, uint8_t timeout_source)
+handle_value_notifications_tx_completed(conn_handle, uint8_t count)
}
class gatts_operations["operations"] {
<<abstract>>
+notify(conn_handle, attr_handle, offset, length, void const*) att::length_t*
+indicate(conn_handle, attr_handle, offset, length, void const*) att::length_t*
+read_authorize_reply(...) std::errc*
+write_authorize_reply(...) std::errc*
+exchange_mtu_reply(conn_handle, att::length_t) std::errc*
+service_add(gatt::service&) std::errc*
}
}
namespace ble_gattc {
class gattc_event_observer["event_observer"] {
+read_characteristic_by_uuid_response(...)
+read_response(...)
+read_multi_response(...)
+write_response(...)
+handle_notification(...)
+handle_indication(...)
+exchange_mtu_response(conn_handle, att::error_code, error_handle, uint16_t server_rx_mtu)
+timeout(conn_handle, att::error_code, error_handle)
+write_command_tx_completed(conn_handle, att::error_code, error_handle, uint8_t count)
}
class gattc_operations["operations"] {
<<abstract>>
+read(conn_handle, attr_handle, att::length_t offset) std::errc*
+write_request(...) std::errc*
+write_command(...) std::errc*
+write_command_signed(...) std::errc*
+write_prepare(...) std::errc*
+write_execute(...) std::errc*
+write_cancel(...) std::errc*
+handle_value_confirm(conn_handle, attr_handle) std::errc*
+exchange_mtu_request(conn_handle, att::length_t mtu_size) std::errc*
+mtu_size_requested() att::length_t
}
class gattc_discovery_operations["discovery_operations"] {
<<interface>>
+discover_primary_services(conn_handle, start, stop) std::errc*
+discover_service_relationships(conn_handle, start, stop) std::errc*
+discover_characteristics(conn_handle, start, stop) std::errc*
+discover_descriptors(conn_handle, start, stop) std::errc*
+discover_attributes(conn_handle, start, stop) std::errc*
+gatt_handles_requested() att::handle_range*
}
class gattc_discovery_observer["discovery_observer"] {
<<interface>>
+service_discovered(...)*
+relationship_discovered(...)*
+characteristic_discovered(..., gatt::properties, ...)*
+descriptor_discovered(...)*
+attribute_discovered(...)*
+discovery_failed(conn_handle, att::error_code)*
}
class gattc_service_builder["service_builder"] {
+free_list : gatt_free_list
-service_discovery : discovery_operations&
-service_container : gatt::service_container∗
-discovery_connection : uint16_t
-discovery_handle_range : std::pair‹uint16_t, uint16_t›
-discovery_iterator : gatt::service_container::discovery_iterator
-descriptor_handle_range : att::handle_range
-completion_notification : completion_notify∗
-discovery_in_progress : bool
+service_builder(discovery_operations&)
+discover_services(conn_handle, gatt::service_container&, first, last, completion_notify*) std::errc
+discover_attributes(conn_handle, gatt::service_container&, first, last, completion_notify*) std::errc
+release_services()
+is_discovering(uint16_t conn_handle) bool
‥ discovery_observer overrides ‥
-discovery_start(...) std::errc
-descriptors_discover_next(...)
-discovery_complete(att::error_code)
-trim_discovery_handle_range()
}
class gattc_builder_completion_notify["service_builder::completion_notify"] {
<<interface>>
+notify(att::error_code)*
}
class gattc_gatt_free_list["service_builder::gatt_free_list"] {
<<struct>>
+services : gatt::service_list_type
+characteristics : gatt::attribute::list_type
+descriptors : gatt::attribute::list_type
}
}
namespace ble_service {
class svc_gap_service["gap_service"] {
}
class svc_device_name["device_name"] {
-device_name_ : char const∗
-device_name_length_ : att::length_t
+device_name()
+device_name(char const*, att::length_t)
+set_device_name(char const*, att::length_t)
}
class svc_appearance["appearance"] {
-appearance_ : gatt::appearance const
+appearance(gatt::appearance)
}
class svc_ppcp["ppcp"] {
<<struct>>
+connection_parameters : gap::connection_parameters const
+ppcp(gap::connection_parameters)
}
class svc_gatt_service["gatt_service"] {
+service_changed : service_changed
}
class svc_service_changed["service_changed"] {
-service_changed_handles_ : handles
-cccd_ : gatt::cccd
+services_changed(uint16_t first, uint16_t last)
}
class svc_service_changed_handles["service_changed::handles"] {
<<struct>>
+first : uint16_t
+last : uint16_t
}
class svc_battery_service["battery_service"] {
}
class svc_battery_level["battery_level"] {
+cccd : gatt::cccd
-battery_percentage_ : uint8_t
+write_battery_percentage(uint8_t)
+read_battery_percentage() uint8_t
}
class svc_battery_power_state["battery_power_state"] {
+cccd : gatt::cccd
-battery_power_state_ : uint8_t
+write_battery_power_state(presence, discharging, charging, level)
+read_battery_power_presence() presence
+read_battery_power_discharging() discharging
+read_battery_power_charging() charging
+read_battery_power_level() level
}
class svc_bps_presence["battery_power_state::presence"] {
<<enumeration>>
unknown = 0
not_supported = 1
not_present = 2
present = 3
}
class svc_bps_discharging["battery_power_state::discharging"] {
<<enumeration>>
unknown = 0
not_supported = 1
not_discharging = 2
discharging = 3
}
class svc_bps_charging["battery_power_state::charging"] {
<<enumeration>>
unknown = 0
not_chargeable = 1
not_charging = 2
charging = 3
}
class svc_bps_level["battery_power_state::level"] {
<<enumeration>>
unknown = 0
not_supported = 1
good = 2
critically_low = 3
}
class svc_current_time_service["current_time_service"] {
+current_time : current_time
}
class svc_date_time["date_time"] {
<<struct>>
+cccd : gatt::cccd
+greg_date : utility::gregorian
}
class svc_day_date_time["day_date_time"] {
<<struct>>
+cccd : gatt::cccd
+greg_date : utility::gregorian
+week_day : utility::gregorian::day_of_week
}
class svc_exact_time_256["exact_time_256"] {
<<struct>>
+cccd : gatt::cccd
+greg_date : utility::gregorian
+week_day : utility::gregorian::day_of_week
+seconds_fraction_256 : uint8_t
}
class svc_current_time["current_time"] {
<<struct>>
+cccd : gatt::cccd
+greg_date : utility::gregorian
+week_day : utility::gregorian::day_of_week
+seconds_fraction_256 : uint8_t
+adjust_reason : adjust_reason
}
class svc_adjust_reason["current_time::adjust_reason : uint8_t"] {
<<enumeration>>
none = 0x00
manual = 0x01
external = 0x02
time_zone = 0x04
dst = 0x08
}
class svc_time_zone["time_zone"] {
<<struct>>
+tz_offset : int8_t
}
class svc_dst_offset["dst_offset"] {
<<struct>>
+offset : offset
}
class svc_dst_offset_offset["dst_offset::offset : uint8_t"] {
<<enumeration>>
standard_time = 0
daylight_time_half = 2
daylight_time = 4
daylight_time_double = 8
}
class svc_time_source["time_source"] {
<<struct>>
+source : source
}
class svc_time_source_source["time_source::source : uint8_t"] {
<<enumeration>>
unknown = 0
ntp = 1
gps = 2
radio = 3
manual = 4
atomic = 5
cell = 6
}
class svc_time_accuracy["time_accuracy"] {
<<struct>>
+out_of_range : uint8_t const = 254$
+unknown : uint8_t const = 255$
+accuracy : uint8_t
}
class svc_device_information_service["device_information_service"] {
}
class svc_serial_number_string["serial_number_string‹string_length›"] {
+serial_number : std::array‹uint8_t, string_length›
+serial_number_string(void const* data, size_t length)
+serial_number_string(char const*)
}
}
namespace ble_service_custom {
class cust_services["services : uint16_t"] {
<<enumeration>>
adc_sensor = 0x0001
}
class cust_characteristics["characteristics : uint16_t"] {
<<enumeration>>
adc_samples = 0x0001
adc_enable = 0x0002
adc_scaling = 0x0003
}
class cust_adc_sensor_service["adc_sensor_service"] {
+adc_sensor_service()
+adc_sensor_service(gatt::attribute_type)
}
class cust_adc_sensor_acquisition["adc_sensor_acquisition‹sample_type›"] {
<<interface>>
+init()*
+conversion_start()*
+conversion_stop()*
}
class cust_adc_samples_characteristic["adc_samples_characteristic‹sample_type, channel_count›"] {
<<struct>>
+cccd : adc_samples_cccd‹sample_type, channel_count›
-adc_sensor_acq_ : adc_sensor_acquisition‹sample_type›∗
-data_ : std::array‹sample_type, channel_count›
+set_adc_sensor_acq(adc_sensor_acquisition‹sample_type›&)
+adc_sensor_acq() adc_sensor_acquisition‹sample_type›∗
+sample_conversion_complete(sample_type const*, uint16_t length)
}
class cust_adc_samples_cccd["adc_samples_cccd‹sample_type, channel_count›"] {
-characteristic_ : adc_samples_characteristic‹sample_type, channel_count›&
+write(...) «override» : starts/stops conversion
}
class cust_adc_enable_characteristic["adc_enable_characteristic‹channel_count›"] {
<<struct>>
+sample_enable : std::array‹bool, channel_count›
}
}
namespace nordic {
class nrd_ble_stack["ble_stack"] {
+ram_base_address : uintptr_t const$
+connection_configuration_tag : uint8_t const
+ble_stack(uint8_t conn_cfg_tag)
‥ stack overrides ‥
+set_link_count(uint8_t peripheral, uint8_t central, uint16_t event_length) std::errc
+set_link_count(uint8_t peripheral, uint8_t central) std::errc
+set_gatt_custom_uuid_count(uint8_t) std::errc
+set_gatt_uuid_auto_add(bool) std::errc
+set_gatt_table_size(size_t) std::errc
+set_service_changed_characteristic(bool) std::errc
}
class nrd_ble_gap_operations["ble_gap_operations"] {
+tx_power_level(int8_t target_power_dBm) int8_t$
‥ gap::operations overrides ‥
}
class nrd_ble_gap_advertising["ble_gap_advertising"] {
-advertising_handle_ : uint8_t
+ble_gap_advertising(uint16_t interval)
+start() «override»
+stop() «override»
}
class nrd_gap_advertising_params_t["gap_advertising_params_t"] {
<<struct · copyable>>
+interval_unspecified : uint16_t const = 0xFFFF$
+interval_unlimited : uint16_t const = 0x0000$
+gap_advertising_params_t(uint16_t interval)
}
class nrd_ble_gap_scanning["ble_gap_scanning"] {
-scan_parameters_ : ble_gap_scan_parameters
-response_data_ : uint8_t[repsonse_max_length]
-nordic_response_data_ : ble_data_t
+ble_gap_scanning()
+ble_gap_scanning(uint16_t interval, uint16_t window)
‥ gap::scanning overrides ‥
-init_response_data()
}
class nrd_ble_gap_scan_parameters["ble_gap_scan_parameters"] {
<<copyable>>
+timeout_minimum : uint16_t const = 0x0001$
+timeout_unlimited : uint16_t const = 0x0000$
+ble_gap_scan_parameters()
+ble_gap_scan_parameters(gap::scan_parameters const&)
-init(gap::scan_parameters const&)
}
class nrd_ble_gap_address["ble_gap_address"] {
<<struct · copyable>>
+address_type(gap::address::type) uint8_t$
+ble_gap_address(gap::address const&)
}
class nrd_ble_gattc_discovery_operations["ble_gattc_discovery_operations"] {
-last_requested_ : att::handle_range
‥ gattc::discovery_operations overrides ‥
}
class nrd_ble_gattc_operations["ble_gattc_operations"] {
-mtu_size_requested_ : att::length_t
‥ gattc::operations overrides ‥
+preload_custom_uuid(att::uuid const&) std::errc
}
class nrd_ble_gatts_operations["ble_gatts_operations"] {
‥ gatts::operations overrides ‥
}
class nrd_req_observer["req_observer"] {
<<interface>>
-hook_ : list_member_hook
-observable_ : req_observable volatile∗
+notify(nrf_sdh_req_evt_t) bool*
+is_attached() bool
}
class nrd_req_observable["req_observable"] {
<<singleton>>
-observer_list_ : observer_list
+instance() req_observable&$
+attach(req_observer&)
+detach(req_observer&)
+notify(nrf_sdh_req_evt_t) bool
}
class nrd_soc_observer["soc_observer"] {
<<interface>>
-hook_ : list_member_hook
-observable_ : soc_observable volatile∗
+notify(NRF_SOC_EVTS)*
+is_attached() bool
}
class nrd_soc_observable["soc_observable"] {
<<singleton>>
-observer_list_ : observer_list
+instance() soc_observable&$
+attach(soc_observer&)
+detach(soc_observer&)
+notify(NRF_SOC_EVTS)
}
class nrd_state_observer["state_observer"] {
<<interface>>
-hook_ : list_member_hook
-observable_ : state_observable volatile∗
+notify(nrf_sdh_state_evt_t)*
+is_attached() bool
}
class nrd_state_observable["state_observable"] {
<<singleton>>
-observer_list_ : observer_list
+instance() state_observable&$
+attach(state_observer&)
+detach(state_observer&)
+notify(nrf_sdh_state_evt_t)
}
class nrd_saadc_aliases["SAADC aliases"] {
<<typedef>>
saadc_input_channel_count : uint8_t = 8$
adc_sensor_acquisition = custom::adc_sensor_acquisition‹int16_t›
saadc_samples_characteristic = custom::adc_samples_characteristic‹int16_t, 8›
saadc_enable_characteristic = custom::adc_enable_characteristic‹8›
saadc_sensor_service = custom::adc_sensor_service
}
}

ext_boost_uuid <|-- att_uuid
att_find_information_response -- att_find_information_response_format : nested
att_write_execute_request -- att_write_execute_request_flags : nested
att_error_response --> att_op_code
att_error_response --> att_error_code
ble_stack -- ble_stack_constraints : nested
ble_stack -- ble_stack_version : nested
common_event_observer ..> common_memory_type
gap_address -- gap_address_type : nested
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
gap_event_observer ..> hci_error_code
gap_event_observer ..> gap_timeout_reason
gap_event_observer ..> gap_phy_layer_parameters
gap_event_observable o-- "*" gap_event_observer : observer_list
gap_event_observer <|-- gap_event_logger
gap_event_observer <|-- gap_connection
prof_connectable_accessor <|-- gap_connection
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
gatt_properties -- gatt_properties_bits : nested
gatt_declaration *-- gatt_properties
gatt_declaration --> gatt_attribute_type
gatt_attribute *-- gatt_declaration
gatt_attribute -- gatt_attribute_list_type : nested
gatt_attribute <|-- gatt_characteristic
gatt_attribute <|-- gatt_descriptor_base
gatt_descriptor_base <|-- gatt_cud
gatt_descriptor_base <|-- gatt_cpfd
gatt_descriptor_base <|-- gatt_cccd
gatt_descriptor_base <|-- gatt_sccd
gatt_descriptor_aliases ..> gatt_cccd : alias
gatt_cpfd --> gatt_format
gatt_cpfd --> gatt_units_type
gatt_descriptor_base --> gatt_characteristic : characteristic_ptr
gatt_characteristic *-- att_uuid
gatt_characteristic o-- "*" gatt_descriptor_base : descriptor_list
gatt_characteristic --> "0..1" gatt_service : service_
gatt_characteristic ..> gatt_characteristic_type
gatt_service *-- gatt_declaration
gatt_service o-- "*" gatt_characteristic : characteristic_list
gatt_service --> "0..1" prof_connectable : connectable_
gatt_service ..> gatt_service_type
gatt_service_include *-- gatt_declaration
gatt_service_include --> gatt_service
gatt_service_include --> "2" gatt_characteristic
ext_intrusive_list <|-- gatt_service_list_type : «bind» service
gatt_service_list_type <|-- gatt_service_container
gatt_service_container o-- "*" gatt_service
gatt_service_container -- gatt_discovery_iterator : nested
gatt_discovery_iterator -- gatt_iterator_node : nested
gatt_discovery_iterator -- gatt_arrow_proxy : nested
gatt_arrow_proxy *-- gatt_iterator_node
gatt_discovery_iterator --> gatt_service_container
gatt_iterator_node --> gatt_service
gatt_iterator_node --> gatt_characteristic
prof_connectable -- prof_connectable_gatts : nested
prof_connectable -- prof_connectable_gattc : nested
prof_connectable -- prof_connectable_container : nested
prof_connectable *-- gatt_service_container
prof_connectable --> ble_stack : stack
prof_connectable --> gap_connection : gap
prof_connectable --> "0..1" gattc_builder_completion_notify
ext_intrusive_list <|-- prof_connectable_container : «bind» connectable
prof_connectable_container o-- "*" prof_connectable
prof_connectable_accessor --> "0..1" prof_connectable : connectable_
prof_connectable_gatts --> gatts_event_observer
prof_connectable_gatts --> gatts_operations
prof_connectable_gattc --> gattc_event_observer
prof_connectable_gattc --> gattc_operations
prof_connectable_gattc --> gattc_service_builder
prof_connectable <|-- prof_peripheral
prof_connectable <|-- prof_central
prof_peripheral --> gap_advertising
prof_peripheral ..> gap_peripheral_connection
prof_central --> gap_scanning
prof_central ..> gap_central_connection
prof_connectable_accessor <|-- gatts_event_observer
prof_connectable_accessor <|-- gatts_operations
gatts_operations ..> gatt_service
prof_connectable_accessor <|-- gattc_event_observer
prof_connectable_accessor <|-- gattc_operations
gattc_discovery_observer <|-- gattc_service_builder
gattc_discovery_observer ..> gatt_properties
gattc_service_builder -- gattc_builder_completion_notify : nested
gattc_service_builder -- gattc_gatt_free_list : nested
gattc_service_builder *-- gatt_discovery_iterator
gattc_service_builder --> gattc_discovery_operations : service_discovery
gattc_service_builder --> "0..1" gatt_service_container
gattc_service_builder --> "0..1" gattc_builder_completion_notify
gattc_operations ..> att_error_code
gatt_service <|-- svc_gap_service
gatt_characteristic <|-- svc_device_name
gatt_characteristic <|-- svc_appearance
gatt_characteristic <|-- svc_ppcp
svc_appearance --> gatt_appearance
svc_ppcp *-- gap_connection_parameters
gatt_service <|-- svc_gatt_service
gatt_characteristic <|-- svc_service_changed
svc_gatt_service *-- svc_service_changed
svc_service_changed -- svc_service_changed_handles : nested
svc_service_changed *-- gatt_cccd
gatt_service <|-- svc_battery_service
gatt_characteristic <|-- svc_battery_level
gatt_characteristic <|-- svc_battery_power_state
svc_battery_level *-- gatt_cccd
svc_battery_power_state *-- gatt_cccd
svc_battery_power_state -- svc_bps_presence : nested
svc_battery_power_state -- svc_bps_discharging : nested
svc_battery_power_state -- svc_bps_charging : nested
svc_battery_power_state -- svc_bps_level : nested
gatt_service <|-- svc_current_time_service
gatt_characteristic <|-- svc_date_time
gatt_characteristic <|-- svc_day_date_time
gatt_characteristic <|-- svc_exact_time_256
gatt_characteristic <|-- svc_current_time
gatt_characteristic <|-- svc_time_zone
gatt_characteristic <|-- svc_dst_offset
gatt_characteristic <|-- svc_time_source
gatt_characteristic <|-- svc_time_accuracy
svc_current_time_service *-- svc_current_time
svc_current_time -- svc_adjust_reason : nested
svc_dst_offset -- svc_dst_offset_offset : nested
svc_time_source -- svc_time_source_source : nested
svc_date_time *-- ext_gregorian
svc_current_time *-- gatt_cccd
gatt_service <|-- svc_device_information_service
gatt_characteristic <|-- svc_serial_number_string
gatt_service <|-- cust_adc_sensor_service
gatt_characteristic <|-- cust_adc_samples_characteristic
gatt_characteristic <|-- cust_adc_enable_characteristic
gatt_cccd <|-- cust_adc_samples_cccd
cust_adc_samples_characteristic *-- cust_adc_samples_cccd : cccd
cust_adc_samples_cccd --> cust_adc_samples_characteristic : characteristic_
cust_adc_samples_characteristic --> "0..1" cust_adc_sensor_acquisition
cust_adc_sensor_service ..> cust_services
cust_adc_samples_characteristic ..> cust_characteristics
ble_stack <|-- nrd_ble_stack
gap_operations <|.. nrd_ble_gap_operations
gap_advertising <|-- nrd_ble_gap_advertising
nrd_ble_gap_advertising ..> nrd_gap_advertising_params_t
ext_ble_gap_adv_params_t <|-- nrd_gap_advertising_params_t
gap_scanning <|-- nrd_ble_gap_scanning
nrd_ble_gap_scanning *-- nrd_ble_gap_scan_parameters
ext_ble_gap_scan_params_t <|-- nrd_ble_gap_scan_parameters
nrd_ble_gap_scan_parameters ..> gap_scan_parameters
ext_ble_gap_addr_t <|-- nrd_ble_gap_address
nrd_ble_gap_address ..> gap_address
gattc_discovery_operations <|.. nrd_ble_gattc_discovery_operations
gattc_operations <|-- nrd_ble_gattc_operations
gatts_operations <|-- nrd_ble_gatts_operations
nrd_req_observable o-- "*" nrd_req_observer
nrd_soc_observable o-- "*" nrd_soc_observer
nrd_state_observable o-- "*" nrd_state_observer
nrd_saadc_aliases ..> cust_adc_sensor_acquisition : «bind»
nrd_saadc_aliases ..> cust_adc_samples_characteristic : «bind»
nrd_saadc_aliases ..> cust_adc_enable_characteristic : «bind»
nrd_saadc_aliases ..> cust_adc_sensor_service

classDef external fill:#eeeeee,stroke:#999999,color:#666666
cssClass "ext_boost_uuid,ext_intrusive_list,ext_less_than_comparable,ext_gregorian,ext_ble_gap_addr_t,ext_ble_gap_scan_params_t,ext_ble_gap_adv_params_t" external
```
