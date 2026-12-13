/**
 * @file ble/hci_error_codes.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/hci_error_codes.h"

namespace ble
{
namespace hci
{

char const* to_string(error_code code)
{
    switch (code)
    {
    case error_code::success:
        return "success";
    case error_code::unknown_hci_command:
        return "unknown_hci_command";
    case error_code::unknown_connection_identifier:
        return "unknown_connection_identifier";
    case error_code::hardware_failure:
        return "hardware_failure";
    case error_code::page_timeout:
        return "page_timeout";
    case error_code::authentication_failure:
        return "authentication_failure";
    case error_code::pin_or_key_missing:
        return "pin_or_key_missing";
    case error_code::memory_capacity_exceeded:
        return "memory_capacity_exceeded";
    case error_code::connection_timeout:
        return "connection_timeout";
    case error_code::connection_limit_exceeded:
        return "connection_limit_exceeded";
    case error_code::synchronous_connection_limit_exceeded:
        return "synchronous_connection_limit_exceeded";
    case error_code::connection_already_exists:
        return "connection_already_exists";
    case error_code::command_disallowed:
        return "command_disallowed";
    case error_code::connection_rejected_limited_resources:
        return "connection_rejected_limited_resources";
    case error_code::connection_rejected_security_reasons:
        return "connection_rejected_security_reasons";
    case error_code::connection_rejected_unacceptable_bd_addr:
        return "connection_rejected_unacceptable_bd_addr";
    case error_code::connection_accept_timeout_exceeded:
        return "connection_accept_timeout_exceeded";
    case error_code::unsupported_feature_or_parameter_value:
        return "unsupported_feature_or_parameter_value";
    case error_code::invalid_hci_command_parameters:
        return "invalid_hci_command_parameters";
    case error_code::remote_user_terminated_connection:
        return "remote_user_terminated_connection";
    case error_code::remote_connection_terminated_low_resources:
        return "remote_connection_terminated_low_resources";
    case error_code::remote_connection_terminated_power_off:
        return "remote_connection_terminated_power_off";
    case error_code::connection_terminated_by_local_host:
        return "connection_terminated_by_local_host";
    case error_code::repeated_attempts:
        return "repeated_attempts";
    case error_code::pairing_not_allowed:
        return "pairing_not_allowed";
    case error_code::unknown_ll_pdu:
        return "unknown_ll_pdu";
    case error_code::unsupported_remote_feature:
        return "unsupported_remote_feature";
    case error_code::sco_offset_rejected:
        return "sco_offset_rejected";
    case error_code::sco_interval_rejected:
        return "sco_interval_rejected";
    case error_code::sco_air_mode_rejected:
        return "sco_air_mode_rejected";
    case error_code::invalid_ll_parameters:
        return "invalid_ll_parameters";
    case error_code::unspecified_error:
        return "unspecified_error";
    case error_code::unsupported_ll_parameter_value:
        return "unsupported_ll_parameter_value";
    case error_code::role_change_not_allowed:
        return "role_change_not_allowed";
    case error_code::ll_response_timeout:
        return "ll_response_timeout";
    case error_code::ll_procedure_collision:
        return "ll_procedure_collision";
    case error_code::ll_pdu_not_allowed:
        return "ll_pdu_not_allowed";
    case error_code::encryption_mode_not_acceptable:
        return "encryption_mode_not_acceptable";
    case error_code::link_key_cannot_be_changed:
        return "link_key_cannot_be_changed";
    case error_code::requested_qos_not_supported:
        return "requested_qos_not_supported";
    case error_code::instant_passed:
        return "instant_passed";
    case error_code::pairing_with_unit_key_not_supported:
        return "pairing_with_unit_key_not_supported";
    case error_code::different_transaction_collision:
        return "different_transaction_collision";
    case error_code::qos_unacceptable_parameter:
        return "qos_unacceptable_parameter";
    case error_code::qos_rejected:
        return "qos_rejected";
    case error_code::channel_classification_not_supported:
        return "channel_classification_not_supported";
    case error_code::insufficient_security:
        return "insufficient_security";
    case error_code::parameter_out_of_mandatory_range:
        return "parameter_out_of_mandatory_range";
    case error_code::role_switch_pending:
        return "role_switch_pending";
    case error_code::reserved_slot_violation:
        return "reserved_slot_violation";
    case error_code::role_switch_failed:
        return "role_switch_failed";
    case error_code::extended_inquiry_response_too_large:
        return "extended_inquiry_response_too_large";
    case error_code::secure_simple_pairing_not_supported_by_host:
        return "secure_simple_pairing_not_supported_by_host";
    case error_code::host_busy_pairing:
        return "host_busy_pairing";
    case error_code::connection_rejected_no_suitable_channel_found:
        return "connection_rejected_no_suitable_channel_found";
    case error_code::controller_busy:
        return "controller_busy";
    case error_code::unacceptable_connection_parameters:
        return "unacceptable_connection_parameters";
    case error_code::advertising_timeout:
        return "advertising_timeout";
    case error_code::connection_terminated_mic_failure:
        return "connection_terminated_mic_failure";
    case error_code::connection_failed_to_be_established:
        return "connection_failed_to_be_established";
    case error_code::mac_connection_failed:
        return "mac_connection_failed";
    case error_code::coarse_clock_adjustment_rejected:
        return "coarse_clock_adjustment_rejected";
    case error_code::type0_submap_not_defined:
        return "type0_submap_not_defined";
    case error_code::unknown_advertising_identifier:
        return "unknown_advertising_identifier";
    case error_code::limit_reached:
        return "limit_reached";
    case error_code::operation_cancelled_by_host:
        return "operation_cancelled_by_host";
    case error_code::packet_too_long:
        return "packet_too_long";
    case error_code::too_late:
        return "too_late";
    case error_code::too_early:
        return "too_early";
    case error_code::insufficient_channels:
        return "insufficient_channels";
    default:
        break;
    }
    return "reserved";
}

} // namespace hci
} // namespace ble
