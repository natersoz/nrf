# nordic (Nordic SoftDevice implementations)

Conventions: deleted copy/move constructors and assignment operators are omitted (unless tagged `copyable`, every class is non-copyable); long parameter lists are elided as `(...)`; very large enums show a sample of values plus a count; `‹ ›` stands for C++ template angle brackets and `∗` for a trailing pointer; grey boxes are types from outside `ble/`.

```mermaid
classDiagram
namespace external {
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
        +interval_default : uint16_t const = 100 msec$
        -advertising_handle_ : uint8_t
        -nordic_config_tag_ : uint8_t const
        +ble_gap_advertising(uint8_t nordic_config_tag, uint16_t interval = interval_unspecified) «explicit»
        +start() std::errc «override»
        +stop() std::errc «override»
    }
    class nrd_gap_advertising_params_t["gap_advertising_params_t"] {
        <<struct · copyable>>
        +unlimited : uint16_t const = 0x0000$
        +gap_advertising_params_t(uint16_t interval)
    }
    class nrd_ble_gap_scanning["ble_gap_scanning"] {
        +connect_timeout : uint16_t const = 500$
        -nordic_config_tag_ : uint8_t const
        -scan_parameters_ : ble_gap_scan_parameters const
        -response_data_ : uint8_t[response_max_length]
        -nordic_response_data_ : ble_data_t
        +ble_gap_scanning(uint8_t nordic_config_tag) «explicit»
        +ble_gap_scanning(uint8_t nordic_config_tag, uint16_t interval, uint16_t window)
        ‥ gap::scanning overrides ‥
        -init_response_data()
    }
    class nrd_ble_gap_scan_parameters["ble_gap_scan_parameters"] {
        <<copyable>>
        +timeout_minimum : uint16_t const = BLE_GAP_SCAN_TIMEOUT_MIN$
        +timeout_unlimited : uint16_t const = BLE_GAP_SCAN_TIMEOUT_UNLIMITED$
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
    }
    class nrd_ble_gatts_operations["ble_gatts_operations"] {
        ‥ gatts::operations overrides ‥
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

nrd_ble_gap_advertising ..> nrd_gap_advertising_params_t
ext_ble_gap_adv_params_t <|-- nrd_gap_advertising_params_t
nrd_ble_gap_scanning *-- nrd_ble_gap_scan_parameters
ext_ble_gap_scan_params_t <|-- nrd_ble_gap_scan_parameters
ext_ble_gap_addr_t <|-- nrd_ble_gap_address

classDef external fill:#eeeeee,stroke:#999999,color:#666666
cssClass "ext_ble_gap_addr_t,ext_ble_gap_scan_params_t,ext_ble_gap_adv_params_t" external
```
