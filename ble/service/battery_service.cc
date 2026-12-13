/**
 * @file ble/service/battery_service.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/service/battery_service.h"
#include "ble/gatts_value_notify.h"
#include "bit_manip.h"
#include "logger.h"

#include <algorithm>

namespace ble
{
namespace service
{

/**
 * Send a changed battery value to the client. A value which is not sent is
 * not resent: the client reads the current value, or receives the next change.
 */
static void battery_value_notify(ble::gatt::characteristic&  characteristic,
                                 ble::gatt::cccd const&      cccd,
                                 uint8_t const&              value)
{
    std::errc const error =
        ble::gatts::value_notify(characteristic, cccd, &value, sizeof(value));

    if ((error != std::errc{}) and
        (error != std::errc::not_connected) and
        (error != std::errc::operation_not_permitted))
    {
        // The client has enabled the value but did not receive this change.
        logger::instance().warn(
            "battery: value 0x%02x not sent (h: 0x%04x): %d %s",
            value, characteristic.value_handle, static_cast<int>(error),
            ble::gatts::is_send_pending(error) ? "pending" : "failed");
    }
}

void battery_level::write_battery_percentage(uint8_t battery_percentage)
{
    battery_percentage = std::min(battery_percentage, battery_percentage_max);
    if (this->battery_percentage_ == battery_percentage)
    {
        return;
    }

    this->battery_percentage_ = battery_percentage;
    battery_value_notify(*this, this->cccd, this->battery_percentage_);
}

uint8_t battery_level::read_battery_percentage() const
{
    return this->battery_percentage_;
}

void battery_power_state::write_battery_power_state(presence     presence_state,
                                                    discharging  discharging_state,
                                                    charging     charging_state,
                                                    level        level_state)
{
    uint8_t state = 0u;
    state = bit_manip::value_set(state, static_cast<uint8_t>(presence_state),    2u, 0u);
    state = bit_manip::value_set(state, static_cast<uint8_t>(discharging_state), 2u, 2u);
    state = bit_manip::value_set(state, static_cast<uint8_t>(charging_state),    2u, 4u);
    state = bit_manip::value_set(state, static_cast<uint8_t>(level_state),       2u, 6u);

    if (this->battery_power_state_ == state)
    {
        return;
    }

    this->battery_power_state_ = state;
    battery_value_notify(*this, this->cccd, this->battery_power_state_);
}

battery_power_state::presence battery_power_state::read_battery_power_presence() const
{
    uint8_t const value = bit_manip::value_get(this->battery_power_state_, 2u, 0u);
    return static_cast<presence>(value);
}

battery_power_state::discharging battery_power_state::read_battery_power_discharging() const
{
    uint8_t const value = bit_manip::value_get(this->battery_power_state_, 2u, 2u);
    return static_cast<discharging>(value);
}

battery_power_state::charging battery_power_state::read_battery_power_charging() const
{
    uint8_t const value = bit_manip::value_get(this->battery_power_state_, 2u, 4u);
    return static_cast<charging>(value);
}

battery_power_state::level battery_power_state::read_battery_power_level() const
{
    uint8_t const value = bit_manip::value_get(this->battery_power_state_, 2u, 6u);
    return static_cast<level>(value);
}

} // namespace service
} // namespace ble

