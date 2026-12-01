# ble::gatt

Conventions: deleted copy/move constructors and assignment operators are omitted (unless tagged `copyable`, every class is non-copyable); long parameter lists are elided as `(...)`; very large enums show a sample of values plus a count; `‹ ›` stands for C++ template angle brackets and `∗` for a trailing pointer; grey boxes are types from outside `ble/`.

```mermaid
classDiagram
namespace external {
    class ext_intrusive_list["boost::intrusive::list‹T›"] {
        <<external>>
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
        +cccd_for_each‹cccd_func_type›(cccd_func_type&&)
        +cccd_set(attribute& cccd, uint16_t configuration_bits)$
        +cccd_reset()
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
gatt_characteristic o-- "*" gatt_descriptor_base : descriptor_list
gatt_characteristic --> "0..1" gatt_service : service_
gatt_characteristic ..> gatt_characteristic_type
gatt_service *-- gatt_declaration
gatt_service o-- "*" gatt_characteristic : characteristic_list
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

classDef external fill:#eeeeee,stroke:#999999,color:#666666
cssClass "ext_intrusive_list" external
```
