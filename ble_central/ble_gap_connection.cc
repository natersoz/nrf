/**
 * @file ble_peripheral_class/ble_gap_connection.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble_gap_connection.h"

#include "ble/profile_connectable.h"
#include "ble/gap_advertising_data.h"
#include "ble/nordic_ble_peer.h"
#include "ble/service/custom_uuid.h"

#include "logger.h"
#include "std_error.h"

#include <algorithm>
#include <cstring>

ble_gap_connection::~ble_gap_connection()
{
}

ble_gap_connection::ble_gap_connection(
    ble::gap::operations&                   operations,
    ble::gap::scanning&                     scanning,
    ble::gap::connection_parameters const&  conn_params,
    ble::att::length_t                      mtu_size,
    rtc&                                    rtc)
    :   super(operations, scanning, conn_params),
        mtu_size_(mtu_size),
        rtc_(rtc),
        scanned_devices_(),
        peer_is_bonded_(false),
        mtu_exchange_deferred_(false),
        negotiation_complete_(this),
        service_discovery_complete_(this)
{
    this->get_negotiation_state().set_completion_notification(&this->negotiation_complete_);
}

void ble_gap_connection::connect(uint16_t                    connection_handle,
                                 ble::gap::address const&    peer_address,
                                 uint8_t                     peer_address_id)
{
    super::connect(connection_handle, peer_address, peer_address_id);

    // The peer manager has already matched a bonded peer to the connection.
    this->peer_is_bonded_ = ble_peer_is_bonded(connection_handle);
    logger::instance().info("gap::connect: h: 0x%04x, bonded: %s",
                            connection_handle,
                            this->peer_is_bonded_ ? "yes" : "no");

    this->get_negotiation_state().set_gap_connection_parameters_pending(true);
    this->get_negotiation_state().set_gatt_mtu_exchange_pending(true);

    ble::gap::operations::status const param_status =
        this->operations().connection_parameter_update_request(
            this->get_connection_handle(), this->get_connection_parameters());
    if (param_status != ble::gap::operations::status::success)
    {
        // No update event follows a refused request; continue with the
        // current parameters so that service discovery is not held up.
        logger::instance().warn("connection_parameter_update_request: h: 0x%04x "
                                "failed: %u", connection_handle,
                                static_cast<unsigned int>(param_status));
        this->get_negotiation_state().set_gap_connection_parameters_pending(false);
    }
    this->exchange_mtu_request();

    // Encrypt the link with the stored keys of a bonded peer;
    // pair and bond with a new peer.
    ble::gap::operations::status const secure_status =
        this->operations().connection_secure(connection_handle);
    if (secure_status != ble::gap::operations::status::success)
    {
        logger::instance().warn("connection_secure: h: 0x%04x failed: %u",
                                connection_handle,
                                static_cast<unsigned int>(secure_status));
    }
}

void ble_gap_connection::disconnect(uint16_t                connection_handle,
                                    ble::hci::error_code    error_code)
{
    // The base class restarts scanning: a new scan session in which every
    // device is logged again.
    this->scanned_devices_.clear();

    super::disconnect(connection_handle, error_code);
    this->peer_is_bonded_ = false;
    this->mtu_exchange_deferred_ = false;

    // Return the discovered services, characteristics and descriptors to the
    // service_builder free lists so that they are available on reconnect.
    this->get_connectable()->gattc.service_builder->release_services();
}

void ble_gap_connection::timeout_expiration(
    uint16_t                    connection_handle,
    ble::gap::timeout_reason    reason)
{
    logger::instance().warn("gap::timeout: h: 0x%04x, reason: %u",
                            connection_handle, static_cast<unsigned int>(reason));

    // The base class restarts scanning after a connect attempt times out.
    // A new scan session: every device is logged again.
    if (reason == ble::gap::timeout_reason::connection)
    {
        this->scanned_devices_.clear();
    }

    super::timeout_expiration(connection_handle, reason);
}

void ble_gap_connection::connection_parameter_update(
    uint16_t                                connection_handle,
    ble::gap::connection_parameters const&  connection_parameters)
{
    (void)connection_handle;
    (void)connection_parameters;
    this->get_negotiation_state().set_gap_connection_parameters_pending(false);
}

void ble_gap_connection::phy_update(
    uint16_t                        connection_handle,
    ble::hci::error_code            status,
    ble::gap::phy_layer_parameters  phy_rx,
    ble::gap::phy_layer_parameters  phy_tx)
{
    (void)connection_handle;
    (void)status;
    (void)phy_tx;
    (void)phy_rx;
}

void ble_gap_connection::link_layer_update(uint16_t    connection_handle,
                                           uint16_t    rx_length_max,
                                           uint16_t    rx_interval_usec_max,
                                           uint16_t    tx_length_max,
                                           uint16_t    tx_interval_usec_max)
{
    (void)connection_handle;
    (void)tx_length_max;
    (void)rx_length_max;
    (void)tx_interval_usec_max;
    (void)rx_interval_usec_max;
}

void ble_gap_connection::security_request(
    uint16_t                                            connection_handle,
    bool                                                bonding,
    ble::gap::security::authentication_required const&  auth_req)
{
    (void)connection_handle;
    (void)bonding;
    (void)auth_req;
}

void ble_gap_connection::security_pairing_request(
    uint16_t                                   connection_handle,
    bool                                       bonding,
    ble::gap::security::pairing_request const& pair_req)
{
    (void)connection_handle;
    (void)bonding;
    (void)pair_req;
}

void ble_gap_connection::security_authentication_key_request(
    uint16_t    connection_handle,
    uint8_t     key_type)
{
    logger::instance().info(
        "gap::security_authentication_key_request: h: 0x%04x, key_type: %u ",
        connection_handle, key_type);
}

void ble_gap_connection::security_information_request(
    uint16_t                                    connection_handle,
    ble::gap::security::key_distribution const& key_dist,
    ble::gap::security::master_id const&        master_id,
    ble::gap::address const&                    peer_address)
{
    (void)connection_handle;
    (void)key_dist;
    (void)master_id;
    (void)peer_address;
}

void ble_gap_connection::security_passkey_display(
    uint16_t                                connection_handle,
    ble::gap::security::pass_key const&     passkey,
    bool                                    match_request)
{
    (void)connection_handle;
    (void)passkey;
    (void)match_request;
}

void ble_gap_connection::security_key_pressed(
    uint16_t                            connection_handle,
    ble::gap::security::passkey_event   key_press_event)
{
    (void)connection_handle;
    (void)key_press_event;
    logger::instance().info("gap::security_key_pressed: h: 0x%04x event: %u",
                            connection_handle, key_press_event);
}

void ble_gap_connection::security_DH_key_calculation_request(
    uint16_t                                connection_handle,
    ble::gap::security::pubk const&         public_key,
    bool                                    oob_required)
{
    (void)connection_handle;
    (void)public_key;
    (void)oob_required;
}

void ble_gap_connection::security_authentication_status(
    uint16_t                                    connection_handle,
    ble::gap::security::pairing_failure         pairing_status,
    uint8_t                                     error_source,
    bool                                        is_bonded,
    uint8_t                                     sec_mode_1_levels,
    uint8_t                                     sec_mode_2_levels,
    ble::gap::security::key_distribution const& kdist_own,
    ble::gap::security::key_distribution const& kdist_peer)
{
    (void)connection_handle;
    (void)pairing_status;
    (void)error_source;
    (void)is_bonded;
    (void)sec_mode_1_levels;
    (void)sec_mode_2_levels;
    (void)kdist_own;
    (void)kdist_peer;
}

void ble_gap_connection::connection_security_update(uint16_t connection_handle,
                                                    uint8_t  security_mode,
                                                    uint8_t  security_level,
                                                    uint8_t  key_size)
{
    (void)connection_handle;
    (void)security_mode;
    (void)security_level;
    (void)key_size;
}

void ble_gap_connection::rssi_update(uint16_t connection_handle,
                                     int8_t   rssi_dBm)
{
    (void)connection_handle;
    (void)rssi_dBm;
}

static bool check_name(ble::gap::ltv_data const &ltv)
{
    constexpr char const  device_name[]      = "periph";
    constexpr std::size_t device_name_length = std::size(device_name) - 1u;

    // length() includes the type octet; the name must be at least as long
    // as the one compared.
    return (ltv.length() >= device_name_length + 1u) and
           (strncmp(device_name, static_cast<char const *>(ltv.data()),
                    device_name_length) == 0);
}

uint32_t ble_gap_connection::time_msec() const
{
    uint64_t const ticks = this->rtc_.get_count_extend_64();
    return static_cast<uint32_t>((ticks * 1000u) / this->rtc_.ticks_per_second());
}

void ble_gap_connection::log_advertising_report(
    ble::gap::address const&    peer_address,
    int8_t                      rssi_dBm,
    bool                        scan_response,
    void const*                 data,
    uint8_t                     data_length)
{
    // The longest name fits within the advertising data, plus a terminator.
    char name[ble::gap::scanning::response_max_length + 1u] = {};

    ble::gap::advertising_data const advertising_data(data, data_length);
    for (ble::gap::advertising_data::iterator adv_iter = advertising_data.begin();
         adv_iter < advertising_data.end(); ++adv_iter)
    {
        ble::gap::ltv_data const& ltv_data = *adv_iter;
        // length() includes the type octet.
        if (((ltv_data.type() == ble::gap::type::local_name_complete) or
             (ltv_data.type() == ble::gap::type::local_name_short)) and
            (ltv_data.length() > 1u))
        {
            std::size_t const name_length =
                std::min<std::size_t>(ltv_data.length() - 1u, sizeof(name) - 1u);
            memcpy(name, ltv_data.data(), name_length);
            break;
        }
    }

    char peer_buffer[ble::gap::address::chars_length];
    peer_address.to_chars(std::begin(peer_buffer), std::end(peer_buffer));

    logger::instance().info(
        "gap::advertising_report: new: %s (type: %u), rssi: %d, scan_resp: %u, "
        "name: '%s', devices: %u",
        peer_buffer, static_cast<unsigned int>(peer_address.type),
        rssi_dBm, scan_response, name,
        static_cast<unsigned int>(this->scanned_devices_.size()));
}

void ble_gap_connection::advertising_report(
    uint16_t                    connection_handle,
    ble::gap::address const&    peer_address,
    ble::gap::address const&    direct_address,
    int8_t                      rssi_dBm,
    bool                        scan_response,
    void const*                 data,
    uint8_t                     data_length)
{
    super::advertising_report(connection_handle,
                              peer_address,
                              direct_address,
                              rssi_dBm,
                              scan_response,
                              data,
                              data_length);

    // Log a report only for a device not seen since scanning started.
    if (this->scanned_devices_.insert(peer_address, this->time_msec()))
    {
        this->log_advertising_report(peer_address, rssi_dBm, scan_response,
                                     data, data_length);
    }

    ble::gap::advertising_data const advertising_data(data, data_length);

    // The iterator stops at malformed data: every LTV object it yields lies
    // within the data received.
    for (ble::gap::advertising_data::iterator adv_iter = advertising_data.begin();
         adv_iter < advertising_data.end(); ++adv_iter)
    {
        ble::gap::ltv_data const& ltv_data = *adv_iter;
        switch (ltv_data.type())
        {
        case ble::gap::type::local_name_complete:
        case ble::gap::type::local_name_short:
            if (check_name(ltv_data))
            {
                logger &logger = logger::instance();
                logger.debug("connect attempt: addr type: %u", peer_address.type);
                logger.write_data(logger::level::debug,
                                  peer_address.octets.data(),
                                  ble::gap::address::octet_length);
                std::errc const error_code = this->scanning().connect(
                    peer_address, this->get_connection_parameters());

                if (is_success(error_code))
                {
                    // Scanning has stopped; the connect attempt ends with
                    // a connection or a timeout.
                    return;
                }

                // connect() logged the failure; keep scanning.
            }
            break;

        default:
            break;
        }
    }

    // The Nordic SoftDevice pauses scanning when it delivers a report.
    // See the comments of struct ble_gap_evt_adv_report_t:
    // "scanning will be paused." Resume it to receive the next report.
    this->scanning().resume();
}

void ble_gap_connection::scan_report_request(
    uint16_t                    connection_handle,
    ble::gap::address const&    peer_address,
    int8_t                      rssi_dBm)
{
    (void)connection_handle;
    (void)peer_address;
    (void)rssi_dBm;
}

/// @todo The following functions should be moved outside of
/// the ble_gap_connection class and into the ble_central_controller class.
void ble_gap_connection::negotiation_complete::notify(enum reason completion_reason)
{
    (void)completion_reason;
    logger& logger = logger::instance();
    logger.info("BLE GAP negotiation complete, starting service discovery");

    this->ble_gap_connection_->get_connectable()->gattc.service_builder->discover_services(
        this->ble_gap_connection_->get_connection_handle(),
        this->ble_gap_connection_->get_connectable()->service_container,
        ble::att::handle_minimum,
        ble::att::handle_maximum,
        &this->ble_gap_connection_->service_discovery_complete_);
}

void ble_gap_connection::exchange_mtu_request()
{
    std::errc const error_code =
        this->get_connectable()->gattc.operations->exchange_mtu_request(
            this->get_connection_handle(), this->mtu_size_);

    this->mtu_exchange_deferred_ =
        (error_code == std::errc::device_or_resource_busy);
    if (this->mtu_exchange_deferred_)
    {
        logger::instance().info("MTU exchange request deferred: busy");
    }
    else if (error_code != std::errc{})
    {
        // No response follows a refused request; continue with the minimum
        // MTU so that service discovery is not held up.
        logger::instance().warn("MTU exchange request failed: %d; using the minimum",
                                static_cast<int>(error_code));
        this->get_negotiation_state().set_gatt_mtu_exchange_pending(false);
    }
}

void ble_gap_connection::gattc_procedure_complete()
{
    if (this->mtu_exchange_deferred_)
    {
        this->exchange_mtu_request();
    }
}

void service_discovery_complete::notify(ble::att::error_code error)
{
    this->ble_gap_connection_->services_discovered(error);
}

void ble_gap_connection::services_discovered(ble::att::error_code error)
{
    logger& logger = logger::instance();
    if (error != ble::att::error_code::success)
    {
        logger.warn("Service discovery failure: %u", error);
        return;
    }

    logger.info("--- Service discovery complete ---");

    // Write the CCCD on every connection, bonded peer or not. A bonded peer
    // restores the CCCD values it stored for this central, but only while its
    // GATT table is unchanged: if it has changed the Peer Manager cannot
    // restore them and the peer would not notify until the bonds are erased.
    // Writing the value which the peer may already have costs one request.
    using namespace ble::service::custom;
    ble::att::uuid const adc_samples_uuid =
        uuid_characteristic(services::adc_sensor, characteristics::adc_samples);

    ble::profile::connectable* const connectable = this->get_connectable();
    ble::gatt::characteristic const* const adc_samples =
        connectable->service_container.find_characteristic(adc_samples_uuid);
    if (adc_samples == nullptr)
    {
        logger.warn("ADC samples characteristic not found");
        return;
    }

    for (ble::gatt::attribute const& descriptor : adc_samples->descriptor_list)
    {
        if (descriptor.decl.attribute_type == ble::gatt::attribute_type::cccd)
        {
            // Static: the value must outlive the asynchronous write request.
            static uint16_t const notifications_enable = 0x0001u;

            logger.info("Enable ADC samples notifications: h: 0x%04x",
                        descriptor.decl.handle);

            std::errc const write_error =
                connectable->gattc.operations->write_request(
                    this->get_connection_handle(),
                    descriptor.decl.handle,
                    &notifications_enable,
                    0u,
                    sizeof(notifications_enable));
            if (not is_success(write_error))
            {
                logger.warn("CCCD write_request failed: %d",
                            static_cast<int>(write_error));
            }
            return;
        }
    }

    logger.warn("ADC samples CCCD not found");
}
