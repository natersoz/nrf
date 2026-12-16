# ble::service and ble::service::custom

Conventions: deleted copy/move constructors and assignment operators are omitted (unless tagged `copyable`, every class is non-copyable); long parameter lists are elided as `(...)`; very large enums show a sample of values plus a count; `‹ ›` stands for C++ template angle brackets and `∗` for a trailing pointer; grey boxes are types from outside `ble/`.

```mermaid
classDiagram
namespace external {
    class ext_gregorian["utility::gregorian"] {
        <<external>>
    }
}
namespace ble_service {
    class svc_gap_service["gap_service"] {
    }
    class svc_device_name["device_name"] {
        -device_name_ : char const* const
        -device_name_length_ : att::length_t const
        +device_name(char const*, att::length_t)
        +data_pointer() «override»
        +data_length() «override»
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
        +service_changed_characteristic : service_changed
    }
    class svc_service_changed["service_changed"] {
        +cccd : gatt::cccd
        +service_changed()
        ‥ the SoftDevice owns the value; sd_ble_gatts_service_changed() indicates ‥
    }
    class svc_battery_service["battery_service"] {
    }
    class svc_battery_level["battery_level"] {
        +battery_percentage_max : uint8_t const = 100$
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
        +current_time_service()
        +current_time_service(gatt::attribute_type)
    }
    class svc_date_time["date_time"] {
        <<struct>>
        +value_length : size_t const = 7$
        +cccd : gatt::cccd
        -value : uint8_t[value_length]
        +set(utility::gregorian const&)
        +date() utility::gregorian
    }
    class svc_day_date_time["day_date_time"] {
        <<struct>>
        +value_length : size_t const = 8$
        +cccd : gatt::cccd
        -value : uint8_t[value_length]
        +set(utility::gregorian const&, day_of_week)
        +date() utility::gregorian
        +week_day() utility::gregorian::day_of_week
    }
    class svc_exact_time_256["exact_time_256"] {
        <<struct>>
        +value_length : size_t const = 9$
        +cccd : gatt::cccd
        -value : uint8_t[value_length]
        +set(utility::gregorian const&, day_of_week, uint8_t fractions_256)
        +date() utility::gregorian
        +week_day() utility::gregorian::day_of_week
        +fractions_256() uint8_t
    }
    class svc_current_time["current_time"] {
        <<struct>>
        +value_length : size_t const = 10$
        +cccd : gatt::cccd
        -value : uint8_t[value_length]
        +set(utility::gregorian const&, day_of_week, uint8_t fractions_256, adjust_reason)
        +date() utility::gregorian
        +week_day() utility::gregorian::day_of_week
        +fractions_256() uint8_t
        +reason() adjust_reason
        ‥ values are packed in the specification byte order ‥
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
        +dst : offset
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
        +time_source_value : source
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
    class svc_serial_number_string["serial_number_string‹string_capacity›"] {
        -serial_number : std::array‹uint8_t, string_capacity›
        -serial_number_length : att::length_t
        +serial_number_string(void const* data, size_t length)
        +serial_number_string(char const*)
        +data_pointer() «override»
        +data_length() «override»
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
        adc_scaling = 0x0003 [reserved]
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
        -data_length_ : att::length_t
        +data_pointer() void const* «override»
        +data_length() att::length_t «override»
        +data_length_max() att::length_t «override»
        +data_length_is_variable() bool «override»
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
        +sample_enable : std::array‹uint8_t, channel_count›
        +channel_enabled(size_t channel) bool
        +data_pointer() «override»
        +data_length() «override»
    }
}

svc_gatt_service *-- svc_service_changed
svc_battery_power_state -- svc_bps_presence : nested
svc_battery_power_state -- svc_bps_discharging : nested
svc_battery_power_state -- svc_bps_charging : nested
svc_battery_power_state -- svc_bps_level : nested
svc_current_time_service *-- svc_current_time
svc_current_time -- svc_adjust_reason : nested
svc_dst_offset -- svc_dst_offset_offset : nested
svc_time_source -- svc_time_source_source : nested
svc_date_time ..> ext_gregorian : encodes
cust_adc_samples_characteristic *-- cust_adc_samples_cccd : cccd
cust_adc_samples_cccd --> cust_adc_samples_characteristic : characteristic_
cust_adc_samples_characteristic --> "0..1" cust_adc_sensor_acquisition
cust_adc_sensor_service ..> cust_services
cust_adc_samples_characteristic ..> cust_characteristics

classDef external fill:#eeeeee,stroke:#999999,color:#666666
cssClass "ext_gregorian" external
```
