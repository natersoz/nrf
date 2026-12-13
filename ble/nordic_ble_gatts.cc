/**
 * @file ble/nordic_ble_gatts.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/nordic_ble_gatts.h"
#include "ble/nordic_ble_att.h"

#include "ble/service/gap_service.h"
#include "ble/service/gatt_service.h"
#include "ble/gatt_enum_types.h"

#include "logger.h"
#include "nordic_error.h"

#include <ble.h>
#include <ble_gatts.h>
#include <nrf_error.h>

#include <cstring>

namespace nordic
{

/** Convert the generic service attribute type to the Nordic symbol
 *
 * @param attr_type The generic attribute type, one of:
 *        ble::gatt::attribute_type::primary_service
 *        ble::gatt::attribute_type::secondary_service
 *
 * @return uint8_t The corresponding Nordic type;
 *                 BLE_GATTS_SRVC_TYPE_INVALID for any other type.
 */
static uint8_t nordic_service_type(ble::gatt::attribute_type attr_type)
{
    switch (attr_type)
    {
    case ble::gatt::attribute_type::primary_service:
        return BLE_GATTS_SRVC_TYPE_PRIMARY;
    case ble::gatt::attribute_type::secondary_service:
        return BLE_GATTS_SRVC_TYPE_SECONDARY;
    default:
        return BLE_GATTS_SRVC_TYPE_INVALID;
    }
}

/**
 * Convert a generic uuid to a Nordic uuid.
 *
 * @param uuid The generic ble::att::uuid to convert to a Nordic type.
 * @return ble_uuid_t The Nordic UUID, ready for use.
 */
static ble_uuid_t nordic_uuid_type(ble::att::uuid const &uuid)
{
    // Nordic's short UUID is 16 bits. A 32-bit Bluetooth SIG UUID must be
    // registered in its 128-bit form, as for a vendor specific UUID.
    if (uuid.is_ble() and (uuid.get_u32() <= UINT16_MAX))
    {
        return from_att_uuid_16(uuid);
    }
    else
    {
        ble_uuid128_t const nordic_uuid_128 = from_att_uuid_128(uuid);

        /*
         * Regarding Nordic handling of 128-bit uuids:
         *
         * Each time sd_ble_uuid_vs_add() is called the 128-bit uuid is added to
         * an array within the softdevice. The index into that array is passed
         * back through the uint8_t *p_uuid_type parameter.
         * The same 128-bit value can be passed multiple times and each repeated
         * time for the same 128-bit value will return the same index.
         * We can just keep adding the base uuid value over and over again
         * and Nordic will return the same index for repeated uuid values.
         * The zero value of this index is BLE_UUID_TYPE_VENDOR_BEGIN.
         */
        uint8_t nordic_index = BLE_UUID_TYPE_VENDOR_BEGIN;
        uint32_t const error = sd_ble_uuid_vs_add(&nordic_uuid_128, &nordic_index);
        if (error == NRF_SUCCESS)
        {
            ble_uuid_t const nordic_uuid = {
                .uuid = uuid.get_u16(),
                .type = nordic_index
            };

            return nordic_uuid;
        }
        else
        {
            char uuid_char_buffer[ble::att::uuid::conversion_length];
            uuid.to_chars(std::begin(uuid_char_buffer), std::end(uuid_char_buffer));

            logger &logger = logger::instance();
            logger.error("sd_ble_uuid_vs_add(%s) failed: 0x%04x '%s'",
                         uuid_char_buffer, error, nordic_error_string(error));
            logger.error("nordic_index: %u, nordic uuid:", nordic_index);
            logger.write_data(logger::level::error,
                              nordic_uuid_128.uuid128,
                              sizeof(nordic_uuid_128.uuid128));
        }
    }

    // Indicate to the caller that this was a fail.
    ble_uuid_t const nordic_uuid = {
        .uuid = 0x0000,
        .type = BLE_UUID_TYPE_UNKNOWN,
    };

    return nordic_uuid;
}

/**
 * Convert the class ble::gatt::properties uint16_t bit-field into the
 * equivalent Nordic bit-field.
 *
 * @param property_bits The bit-field extracted from the ble::gatt::properties
 * class using the function ble::gatt::properties::get().
 *
 * @return ble_gatt_char_props_t The Nordic properties bit-field.
 */
static ble_gatt_char_props_t nordic_properties(uint16_t property_bits)
{
    ble_gatt_char_props_t const nordic_props = {
        .broadcast      = bool(property_bits & ble::gatt::properties::broadcast),
        .read           = bool(property_bits & ble::gatt::properties::read),
        .write_wo_resp  = bool(property_bits & ble::gatt::properties::write_without_response),
        .write          = bool(property_bits & ble::gatt::properties::write),
        .notify         = bool(property_bits & ble::gatt::properties::notify),
        .indicate       = bool(property_bits & ble::gatt::properties::indicate),
        .auth_signed_wr = bool(property_bits & ble::gatt::properties::write_with_signature),
    };

    return nordic_props;
}

/**
 * Convert the class ble::gatt::properties uint16_t extended bit-field into the
 * equivalent Nordic extended bit-field.
 *
 * @param property_bits The bit-field extracted from the ble::gatt::properties
 * class using the function ble::gatt::properties::get().
 *
 * @return ble_gatt_char_ext_props_t The Nordic extended properties bit-field.
 */
static ble_gatt_char_ext_props_t nordic_properties_ext(uint16_t property_bits)
{
    ble_gatt_char_ext_props_t const nordic_props_ext = {
        .reliable_wr    = bool(property_bits & ble::gatt::properties::write_reliable),
        .wr_aux         = bool(property_bits & ble::gatt::properties::write_aux),
    };

    return nordic_props_ext;
}

static ble_gatts_char_pf_t nordic_presentation_descriptor(
    ble::gatt::characteristic_presentation_format_descriptor const *presd)
{
    if (presd)
    {
        ble_gatts_char_pf_t const pf = {
            .format     = static_cast<uint8_t>(presd->format),
            .exponent   = presd->exponent,
            .unit       = static_cast<uint16_t>(presd->units),
            .name_space = presd->name_space,
            .desc       = presd->description,
        };
        return pf;
    }
    else
    {
        ble_gatts_char_pf_t pf;
        memset(&pf, 0, sizeof(pf));
        return pf;
    }
}

/// Permissions: the operation is not allowed.
static constexpr ble_gap_conn_sec_mode_t const access_none = { .sm = 0u, .lv = 0u };

/// Permissions: the operation is allowed without security.
/// @todo These get changed once SM is better understood.
static constexpr ble_gap_conn_sec_mode_t const access_open = { .sm = 1u, .lv = 1u };

static ble_gap_conn_sec_mode_t read_permission(uint16_t property_bits)
{
    return (property_bits & ble::gatt::properties::read) ? access_open
                                                         : access_none;
}

static ble_gap_conn_sec_mode_t write_permission(uint16_t property_bits)
{
    uint16_t constexpr const write_bits =
        ble::gatt::properties::write                    |
        ble::gatt::properties::write_without_response   |
        ble::gatt::properties::write_with_signature     |
        ble::gatt::properties::write_reliable;

    return (property_bits & write_bits) ? access_open : access_none;
}

/**
 * Find the handle of a descriptor of the most recently added characteristic.
 * Used for descriptors which the softdevice creates without returning a handle.
 *
 * @param value_handle The characteristic value handle.
 * @param uuid_16      The descriptor UUID.
 *
 * @return uint16_t The descriptor handle; ble::att::handle_invalid if not found.
 */
static uint16_t find_descriptor_handle(uint16_t value_handle, uint16_t uuid_16)
{
    ble_uuid_t uuid;
    for (uint16_t handle = value_handle + 1u;
         sd_ble_gatts_attr_get(handle, &uuid, nullptr) == NRF_SUCCESS; ++handle)
    {
        if ((uuid.type == BLE_UUID_TYPE_BLE) and (uuid.uuid == uuid_16))
        {
            return handle;
        }
    }

    return ble::att::handle_invalid;
}

/**
 * Add a descriptor, which is not one of those that the softdevice adds along
 * with the characteristic, to the most recently added characteristic.
 *
 * @return uint32_t The Nordic error code.
 */
static uint32_t gatts_descriptor_add(uint16_t               value_handle,
                                     ble::gatt::attribute&  descriptor)
{
    logger &logger = logger::instance();

    uint16_t const uuid_16 = static_cast<uint16_t>(descriptor.decl.attribute_type);
    uint16_t const property_bits = descriptor.decl.properties.get();

    // The softdevice may access the data directly. Use the const accessor to
    // determine whether there is any; the non-const accessor logs its absence.
    ble::gatt::attribute const& descriptor_const = descriptor;
    bool const has_data = (descriptor_const.data_pointer() != nullptr);

    ble_uuid_t const nordic_uuid = {
        .uuid = uuid_16,
        .type = BLE_UUID_TYPE_BLE
    };

    uint8_t const value_location = has_data ? BLE_GATTS_VLOC_USER
                                            : BLE_GATTS_VLOC_STACK;

    ble_gatts_attr_md_t const metadata = {
        .read_perm  = read_permission(property_bits),
        .write_perm = write_permission(property_bits),
        .vlen       = descriptor.data_length_is_variable(),
        .vloc       = value_location,
        .rd_auth    = false,
        .wr_auth    = false,
    };

    ble_gatts_attr_t const attribute = {
        .p_uuid     = &nordic_uuid,
        .p_attr_md  = &metadata,
        .init_len   = descriptor.data_length(),
        .init_offs  = 0u,
        .max_len    = descriptor.data_length_max(),
        .p_value    = has_data ? static_cast<uint8_t*>(descriptor.data_pointer())
                               : nullptr,
    };

    uint16_t handle = ble::att::handle_invalid;
    uint32_t const error = sd_ble_gatts_descriptor_add(value_handle, &attribute, &handle);

    if (error == NRF_SUCCESS)
    {
        descriptor.decl.handle = handle;
        logger.debug("descriptor 0x%04x handle: 0x%04x", uuid_16, handle);
    }
    else
    {
        logger.error("sd_ble_gatts_descriptor_add(0x%04x) failed: 0x%04x '%s'",
                     uuid_16, error, nordic_error_string(error));
    }

    return error;
}

/**
 * Add the service characteristic to the GATT server using the Nordic softdevice.
 *
 * @param service_handle The service handle.
 * @param [inout] characteristic The characteristic.
 * The following elements of the characteristic class are modified:
 * - The handle for the characteristic attribute value.
 * - The handles for the characteristic descriptors.
 * - The data pointer from the characteristic attribute is given to the
 *   softdevice as writeable.
 *
 * @return uint32_t The Nordic error code.
 * @retval NRF_SUCCESS if successful.
 */
static uint32_t gatts_characteristic_add(uint16_t service_handle,
                                         ble::gatt::characteristic &characteristic)
{
    logger &logger = logger::instance();

    // The characteristic descriptors supported by Nordic.
    ble::gatt::characteristic_user_descriptor                 *userd = nullptr;
    ble::gatt::client_characteristic_configuration_descriptor *cccd  = nullptr;
    ble::gatt::server_characteristic_configuration_descriptor *sccd  = nullptr;
    ble::gatt::characteristic_presentation_format_descriptor  *presd = nullptr;

    // Loop through the characteristic descriptors and find the ones supported by Nordic.
    for (ble::gatt::attribute &node : characteristic.descriptor_list)
    {
        // Note: with --rtti turned off in the compiler we have to use
        // static_cast<> instead of dynamic_cast<>. Only a typed descriptor is
        // the class which its attribute type names.
        bool const is_typed =
            static_cast<ble::gatt::descriptor_base&>(node).is_typed();

        switch (is_typed ? node.decl.attribute_type
                         : ble::gatt::attribute_type::undefined)
        {
        case ble::gatt::attribute_type::characteristic_user_description:
            userd = static_cast<ble::gatt::characteristic_user_descriptor*>(&node);
            break;
        case ble::gatt::attribute_type::client_characteristic_configuration:
            cccd = static_cast<ble::gatt::client_characteristic_configuration_descriptor*>(&node);
            break;
        case ble::gatt::attribute_type::server_characteristic_configuration:
            sccd = static_cast<ble::gatt::server_characteristic_configuration_descriptor*>(&node);
            break;
        case ble::gatt::attribute_type::characteristic_presentation_format:
            presd = static_cast<ble::gatt::characteristic_presentation_format_descriptor*>(&node);
            break;
        default:
            break;
        }
    }

    uint16_t const property_bits    = characteristic.decl.properties.get();
    ble_gatts_char_pf_t const pf    = nordic_presentation_descriptor(presd);

    // The softdevice creates the CCCD and SCCD according to the properties.
    bool const has_cccd = bool(property_bits & (ble::gatt::properties::notify |
                                                ble::gatt::properties::indicate));
    bool const has_sccd = bool(property_bits & ble::gatt::properties::broadcast);

    if ((has_cccd != (cccd != nullptr)) or (has_sccd != (sccd != nullptr)))
    {
        char uuid_char_buffer[ble::att::uuid::conversion_length];
        characteristic.uuid.to_chars(std::begin(uuid_char_buffer), std::end(uuid_char_buffer));
        logger.warn("characteristic %s: properties: 0x%04x, cccd: %u, sccd: %u",
                    uuid_char_buffer, property_bits,
                    cccd != nullptr, sccd != nullptr);
    }

    // If not specified, the permissions of these descriptors are derived from
    // those of the characteristic value. A CCCD must be writable even though
    // the value may not be.
    ble_gatts_attr_md_t const configuration_metadata = {
        .read_perm  = access_open,
        .write_perm = access_open,
        .vlen       = false,
        .vloc       = BLE_GATTS_VLOC_STACK,
        .rd_auth    = false,
        .wr_auth    = false,
    };

    ble_gatts_attr_md_t const user_description_metadata = {
        .read_perm  = access_open,
        .write_perm = (property_bits & ble::gatt::properties::write_aux)
                      ? access_open : access_none,
        .vlen       = false,
        .vloc       = BLE_GATTS_VLOC_STACK,
        .rd_auth    = false,
        .wr_auth    = false,
    };

    constexpr uint16_t const u16_zero   = 0u;
    constexpr uint8_t  const vloc_stack = BLE_GATTS_VLOC_STACK;
    constexpr uint8_t  const vloc_user  = BLE_GATTS_VLOC_USER;

    ble_gatts_char_md_t const characteristic_metadata = {
        .char_props                 = nordic_properties(property_bits),
        .char_ext_props             = nordic_properties_ext(property_bits),
        .p_char_user_desc           = userd ? reinterpret_cast<uint8_t const*>(userd->user_string_ptr) : nullptr,
        .char_user_desc_max_size    = userd ? userd->user_string_length : u16_zero,
        .char_user_desc_size        = userd ? userd->user_string_length : u16_zero,
        .p_char_pf                  = presd ? &pf : nullptr,

        // Metadata for 0x2901 user_descr, 0x2902 cccd, 0x2903 sccd.
        .p_user_desc_md             = userd    ? &user_description_metadata : nullptr,
        .p_cccd_md                  = has_cccd ? &configuration_metadata    : nullptr,
        .p_sccd_md                  = has_sccd ? &configuration_metadata    : nullptr,
    };

    ble_gatts_attr_md_t const attribute_metadata = {
        .read_perm                  = read_permission(property_bits),
        .write_perm                 = write_permission(property_bits),
        .vlen                       = characteristic.data_length_is_variable(),
        .vloc                       = (characteristic.data_pointer() == nullptr) ?
                                      vloc_stack : vloc_user,

        /// @todo These get changed once SM is better understood.
        .rd_auth                    = false,    /// @todo SM authorization and value will be requested from the application on every read operation.
        .wr_auth                    = false,    /// @todo SM Write authorization will be requested from the application on every Write Request operation (but not Write Command).
    };

    ble_uuid_t const nordic_uuid = nordic_uuid_type(characteristic.uuid);

    ble_gatts_attr_t const characteristic_attribute_value = {
        .p_uuid                     = &nordic_uuid,
        .p_attr_md                  = &attribute_metadata,
        .init_len                   = characteristic.data_length(),
        .init_offs                  = u16_zero,
        .max_len                    = characteristic.data_length_max(),
        .p_value                    = static_cast<uint8_t*>(characteristic.data_pointer()),
    };

    ble_gatts_char_handles_t gatt_handles;
    memset(&gatt_handles, 0, sizeof(gatt_handles));

    uint32_t const error = sd_ble_gatts_characteristic_add(service_handle,
                                                           &characteristic_metadata,
                                                           &characteristic_attribute_value,
                                                           &gatt_handles);

    char uuid_char_buffer[ble::att::uuid::conversion_length];
    characteristic.uuid.to_chars(std::begin(uuid_char_buffer), std::end(uuid_char_buffer));
    if (error == NRF_SUCCESS)
    {
        logger.debug("sd_ble_gatts_characteristic_add(%s): OK", uuid_char_buffer);
    }
    else
    {
        // The handles were not assigned.
        logger.error("sd_ble_gatts_characteristic_add(%s) failed: 0x%04x '%s'",
                     uuid_char_buffer, error, nordic_error_string(error));
        return error;
    }

    characteristic.decl.handle  = gatt_handles.value_handle - 1u;
    characteristic.value_handle = gatt_handles.value_handle;
    logger.debug("handles: decl: 0x%04x, value: 0x%04x",
                 characteristic.decl.handle, characteristic.value_handle);

    if (userd)
    {
        logger.debug("userd handle: 0x%04x", gatt_handles.user_desc_handle);
        userd->decl.handle = gatt_handles.user_desc_handle;
    }

    if (cccd)
    {
        logger.debug("cccd  handle: 0x%04x", gatt_handles.cccd_handle);
        cccd->decl.handle = gatt_handles.cccd_handle;
    }

    if (sccd)
    {
        logger.debug("sccd  handle: 0x%04x", gatt_handles.sccd_handle);
        sccd->decl.handle = gatt_handles.sccd_handle;
    }

    if (presd)
    {
        // The softdevice does not return the handle of this descriptor.
        presd->decl.handle = find_descriptor_handle(
            gatt_handles.value_handle,
            static_cast<uint16_t>(
                ble::gatt::attribute_type::characteristic_presentation_format));
        logger.debug("presd handle: 0x%04x", presd->decl.handle);
    }

    // Add the remaining descriptors.
    for (ble::gatt::attribute &node : characteristic.descriptor_list)
    {
        uint32_t descriptor_error = NRF_SUCCESS;

        switch (node.decl.attribute_type)
        {
        case ble::gatt::attribute_type::characteristic_user_description:
        case ble::gatt::attribute_type::client_characteristic_configuration:
        case ble::gatt::attribute_type::server_characteristic_configuration:
        case ble::gatt::attribute_type::characteristic_presentation_format:
            // Added with the characteristic.
            break;

        case ble::gatt::attribute_type::characteristic_extended_properties:
            // Added by the softdevice according to the extended properties.
            node.decl.handle = find_descriptor_handle(
                gatt_handles.value_handle,
                static_cast<uint16_t>(
                    ble::gatt::attribute_type::characteristic_extended_properties));
            break;

        case ble::gatt::attribute_type::undefined:
            logger.warn("descriptor of undefined type is not added");
            break;

        default:
            descriptor_error = gatts_descriptor_add(gatt_handles.value_handle, node);
            break;
        }

        if (descriptor_error != NRF_SUCCESS)
        {
            return descriptor_error;
        }
    }

    return error;
}

static uint32_t nordic_add_gap_service(ble::gatt::service const& service)
{
    uint32_t error_return = NRF_SUCCESS;
    logger   &logger      = logger::instance();

    for (ble::gatt::attribute const &attr_node : service.characteristic_list)
    {
        uint32_t error = NRF_SUCCESS;

        ble::gatt::characteristic const& node =
            static_cast<ble::gatt::characteristic const&>(attr_node);

        // The GAP service holds only 16-bit Bluetooth assigned characteristics.
        if (not (node.uuid.is_ble() and (node.uuid.get_u32() <= UINT16_MAX)))
        {
            char uuid_char_buffer[ble::att::uuid::conversion_length];
            node.uuid.to_chars(std::begin(uuid_char_buffer), std::end(uuid_char_buffer));
            logger.warn("GAP service: characteristic %s ignored: not 16-bit",
                        uuid_char_buffer);
            continue;
        }

        auto const uuid = static_cast<ble::gatt::characteristic_type>(node.uuid.get_u16());
        switch(uuid)
        {
        case ble::gatt::characteristic_type::device_name:
            {
                // The write permission of the Device Name: no access, so a
                // peer cannot rename the device. It is always readable.
                ble_gap_conn_sec_mode_t const security_mode = {
                    .sm = 0u,
                    .lv = 0u,
                };

                uint8_t const* utf8_ptr = static_cast<uint8_t const *>(node.data_pointer());
                uint16_t utf8_len = node.data_length();
                error = sd_ble_gap_device_name_set(&security_mode, utf8_ptr, utf8_len);

                if (error != NRF_SUCCESS)
                {
                    logger.error("sd_ble_gap_device_name_set() failed: 0x%04x '%s'",
                                 error, nordic_error_string(error));
                }
            }
            break;

        case ble::gatt::characteristic_type::appearance:
            {
                uint16_t const *appearance_ptr = static_cast<uint16_t const*>(node.data_pointer());
                if ((appearance_ptr == nullptr) or (node.data_length() != sizeof(uint16_t)))
                {
                    logger.error("invalid appearance: data: %p, length: %u",
                                 appearance_ptr, node.data_length());
                    error = NRF_ERROR_INVALID_LENGTH;
                    break;
                }

                error = sd_ble_gap_appearance_set(*appearance_ptr);

                if (error != NRF_SUCCESS)
                {
                    logger.error("sd_ble_gap_appearance_set() failed: 0x%04x '%s'",
                                 error, nordic_error_string(error));
                }
            }
            break;

        case ble::gatt::characteristic_type::ppcp:
            {
                ble::gap::connection_parameters const *connection_parameters_ptr =
                    static_cast<ble::gap::connection_parameters const*>(node.data_pointer());
                if ((connection_parameters_ptr == nullptr) or
                    (node.data_length() != sizeof(ble::gap::connection_parameters)))
                {
                    logger.error("invalid connection_parameters: data: %p, length: %u",
                                 connection_parameters_ptr, node.data_length());
                    error = NRF_ERROR_INVALID_LENGTH;
                    break;
                }

                ble_gap_conn_params_t const gap_conn_params = {
                    .min_conn_interval = connection_parameters_ptr->interval_min,
                    .max_conn_interval = connection_parameters_ptr->interval_max,
                    .slave_latency     = connection_parameters_ptr->slave_latency,
                    .conn_sup_timeout  = connection_parameters_ptr->supervision_timeout,
                };

                error = sd_ble_gap_ppcp_set(&gap_conn_params);

                if (error != NRF_SUCCESS)
                {
                    logger.error("sd_ble_gap_ppcp_set() failed: 0x%04x '%s'",
                                 error, nordic_error_string(error));
                }
            }
            break;

        default:
            // Unknown characteristic for the GAP service.
            break;
        }

        error_return = (error_return == NRF_SUCCESS)? error : error_return;
    }

    return error_return;
}

/**
 * The softdevice adds the GATT service 0x1801 and its Service Changed
 * characteristic itself and does not report their handles. Find them and set
 * them in the service, so that writes to the Service Changed CCCD are found
 * in the service container.
 *
 * Layout: service declaration, characteristic declaration, value 0x2A05, CCCD.
 */
static void nordic_gatt_service_handles(ble::gatt::service& service)
{
    logger &logger = logger::instance();

    constexpr uint16_t const uuid_service_changed =
        static_cast<uint16_t>(ble::gatt::characteristic_type::service_changed);

    uint16_t value_handle = ble::att::handle_invalid;
    ble_uuid_t uuid;
    for (uint16_t handle = 1u;
         sd_ble_gatts_attr_get(handle, &uuid, nullptr) == NRF_SUCCESS; ++handle)
    {
        if ((uuid.type == BLE_UUID_TYPE_BLE) and (uuid.uuid == uuid_service_changed))
        {
            value_handle = handle;
            break;
        }
    }

    if (value_handle == ble::att::handle_invalid)
    {
        logger.warn("GATT service: Service Changed characteristic not found");
        return;
    }

    uint16_t const cccd_handle = find_descriptor_handle(
        value_handle,
        static_cast<uint16_t>(ble::gatt::attribute_type::client_characteristic_configuration));

    service.decl.handle = value_handle - 2u;
    service.end_handle  = (cccd_handle != ble::att::handle_invalid) ? cccd_handle
                                                                    : value_handle;

    ble::att::uuid const service_changed_uuid(ble::gatt::characteristic_type::service_changed);
    for (ble::gatt::attribute &attr_node : service.characteristic_list)
    {
        ble::gatt::characteristic& characteristic =
            static_cast<ble::gatt::characteristic&>(attr_node);
        if (characteristic.uuid != service_changed_uuid)
        {
            continue;
        }

        characteristic.decl.handle  = value_handle - 1u;
        characteristic.value_handle = value_handle;
        for (ble::gatt::attribute &descriptor : characteristic.descriptor_list)
        {
            if (descriptor.decl.attribute_type ==
                ble::gatt::attribute_type::client_characteristic_configuration)
            {
                descriptor.decl.handle = cccd_handle;
            }
        }
    }

    logger.debug("GATT service handles: [0x%04x, 0x%04x], service changed: 0x%04x, cccd: 0x%04x",
                 service.decl.handle, service.end_handle, value_handle, cccd_handle);
}

uint32_t gatts_service_add(ble::gatt::service& service)
{
    uint32_t           error     = NRF_SUCCESS;
    logger           &logger     = logger::instance();
    uint8_t    const nordic_type = nordic_service_type(service.decl.attribute_type);
    ble_uuid_t const nordic_uuid = nordic_uuid_type(service.uuid);

    char uuid_char_buffer[ble::att::uuid::conversion_length];
    service.uuid.to_chars(std::begin(uuid_char_buffer), std::end(uuid_char_buffer));

    if (nordic_type == BLE_GATTS_SRVC_TYPE_INVALID)
    {
        logger.error("gatts_service_add(%s): not a primary or secondary service: 0x%04x",
                     uuid_char_buffer,
                     static_cast<unsigned int>(service.decl.attribute_type));
        return NRF_ERROR_INVALID_PARAM;
    }

    if (nordic_uuid.type == BLE_UUID_TYPE_UNKNOWN)
    {
        // nordic_uuid_type() logged the failure.
        return NRF_ERROR_INVALID_PARAM;
    }

    // The GAP service 0x1800 and the GATT service 0x1801 will return NRF_ERROR_FORBIDDEN
    // if they are added to the service tree using sd_ble_gatts_service_add().
    // Nordic provides other means for these since they affect the GAP and GATT handling.
    if ((nordic_uuid.type == BLE_UUID_TYPE_BLE) and (nordic_uuid.uuid == 0x1800u))
    {
        error = nordic_add_gap_service(service);

        if (error == NRF_SUCCESS)
        {
            logger.debug("nordic_add_gap_service (0x%04x): OK", nordic_uuid.uuid);
        }
        else
        {
            logger.error("nordic_add_gap_service (0x%04x): failed: 0x%04x '%s'",
                         nordic_uuid.uuid, error, nordic_error_string(error));
        }
    }
    else if ((nordic_uuid.type == BLE_UUID_TYPE_BLE) and (nordic_uuid.uuid == 0x1801u))
    {
        /* The softdevice adds the service and its Service Changed
         * characteristic; see nordic::ble_stack::init() and
         * set_service_changed_characteristic(), which call:
         *   sd_ble_cfg_set(BLE_GATTS_CFG_SERVICE_CHANGED, &ble_cfg, ram_base_address);
         * Nordic does not allow changes once the stack is enabled.
         * Only the handles are set here.
         */
        nordic_gatt_service_handles(service);
    }
    else
    {
        error = sd_ble_gatts_service_add(nordic_type,
                                         &nordic_uuid,
                                         &service.decl.handle);

        if (error == NRF_SUCCESS)
        {
            logger.debug("sd_ble_gatts_service_add(%s): OK", uuid_char_buffer);

            for (ble::gatt::attribute &attr_node : service.characteristic_list)
            {
                ble::gatt::characteristic& node =
                    static_cast<ble::gatt::characteristic&>(attr_node);

                error = gatts_characteristic_add(service.decl.handle, node);
                if (error != NRF_SUCCESS)
                {
                    break;
                }
            }
        }
        else
        {
            logger.error("sd_ble_gatts_service_add(%s) failed: 0x%04x '%s'",
                         uuid_char_buffer, error, nordic_error_string(error));
        }
    }

    return error;
}

} // namespace nordic

