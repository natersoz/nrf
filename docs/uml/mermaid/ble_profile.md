# ble::stack, ble::profile, ble::gatts and ble::gattc

Conventions: deleted copy/move constructors and assignment operators are omitted (unless tagged `copyable`, every class is non-copyable); long parameter lists are elided as `(...)`; very large enums show a sample of values plus a count; `‹ ›` stands for C++ template angle brackets and `∗` for a trailing pointer; grey boxes are types from outside `ble/`.

```mermaid
classDiagram
namespace external {
    class ext_intrusive_list["boost::intrusive::list‹T›"] {
        <<external>>
    }
}
namespace ble {
    class ble_stack["stack"] {
        <<abstract>>
        #constraints_ : constraints
        +init(unsigned peripheral_count, unsigned central_count) std::errc «nodiscard»*
        +set_mtu_max_size(att::length_t) std::errc «nodiscard»*
        +enable() std::errc «nodiscard»*
        +disable() std::errc «nodiscard»*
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
        +service_add(gatt::service&) std::errc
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
        +notify(conn_handle, attr_handle, offset, length, void const*) std::errc*
        +indicate(conn_handle, attr_handle, offset, length, void const*) std::errc*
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
        +mtu_size_requested_clear()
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

ble_stack -- ble_stack_constraints : nested
ble_stack -- ble_stack_version : nested
prof_connectable -- prof_connectable_gatts : nested
prof_connectable -- prof_connectable_gattc : nested
prof_connectable -- prof_connectable_container : nested
prof_connectable --> ble_stack : stack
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
prof_connectable_accessor <|-- gatts_event_observer
prof_connectable_accessor <|-- gatts_operations
prof_connectable_accessor <|-- gattc_event_observer
prof_connectable_accessor <|-- gattc_operations
gattc_discovery_observer <|-- gattc_service_builder
gattc_service_builder -- gattc_builder_completion_notify : nested
gattc_service_builder -- gattc_gatt_free_list : nested
gattc_service_builder --> gattc_discovery_operations : service_discovery
gattc_service_builder --> "0..1" gattc_builder_completion_notify

classDef external fill:#eeeeee,stroke:#999999,color:#666666
cssClass "ext_intrusive_list" external
```
