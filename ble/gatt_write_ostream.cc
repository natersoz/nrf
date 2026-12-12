/**
 * @file ble/gatt_write_ostream.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "ble/gatt_write_ostream.h"
#include "ble/gatt_enum_types_strings.h"
#include "ble/gatt_descriptors.h"
#include "ble/uuid.h"

#include "stream.h"
#include "vwritef.h"

#include <algorithm>
#include <cstring>
#include <iterator>

namespace ble
{
namespace gatt
{

/// The column width of the text preceding an attribute's declaration.
/// "service:        " (16) + 8 hex digits + a 28 character name, or
/// "service:        " (16) + a 36 character 128-bit UUID string.
static constexpr std::size_t const label_width       = 52u;
static constexpr std::size_t const type_name_width   = 28u;
static constexpr std::size_t const descriptor_indent = 4u;

static void write_padding(io::output_stream& os, std::size_t count, char pad_char = ' ')
{
    for (; count > 0u; --count)
    {
        os.write(&pad_char, sizeof(pad_char));
    }
}

/// Pad from the column already written to the end of the label column.
static void write_label_padding(io::output_stream& os, std::size_t written)
{
    write_padding(os, label_width - std::min(written, label_width));
}

static void declaration_write(io::output_stream&            os,
                              ble::gatt::declaration const& decl)
{
    char buffer[ble::gatt::declaration::conversion_length];
    std::size_t const length =
        decl.to_chars(std::begin(buffer), std::end(buffer)).ptr - std::begin(buffer);
    os.write(buffer, length);
}

static void attribute_base_write(io::output_stream&          os,
                                 ble::gatt::attribute const& attribute)
{
    os.write(" ", 1u);
    declaration_write(os, attribute.decl);
    writef(os, " data_length: %3u / %3u", attribute.data_length(),
                                          attribute.data_length_max());
}

/**
 * Write the UUID of a service or characteristic.
 * A Bluetooth SIG UUID is written as 8 hex digits followed by its type name,
 * right aligned; any other UUID is written as its full string.
 *
 * @return std::size_t The number of characters written.
 */
static std::size_t uuid_write(io::output_stream&    os,
                              ble::att::uuid const& uuid,
                              char const*           type_name)
{
    if (uuid.is_ble())
    {
        std::size_t written = writef(os, "%08x", uuid.get_u32());
        std::size_t const name_length = std::strlen(type_name);
        std::size_t const n_padding   =
            type_name_width - std::min(name_length, type_name_width);
        write_padding(os, n_padding);
        os.write(type_name, name_length);
        return written + n_padding + name_length;
    }

    char buffer[ble::att::uuid::conversion_length];
    std::size_t const length = uuid.to_chars(
        std::begin(buffer), std::end(buffer)).ptr - std::begin(buffer);
    os.write(buffer, length);
    return length;
}

static void descriptor_cccd_write(io::output_stream&     os,
                                  ble::gatt::cccd const& descriptor)
{
    write_padding(os, descriptor_indent);
    std::size_t const written = descriptor_indent + writef(
        os, "cccd: 0x%04x %c%c",
        descriptor.configuration_bits,
        (descriptor.notifications_enabled() ? 'n' : '-'),
        (descriptor.indications_enabled()   ? 'i' : '-'));
    write_label_padding(os, written);
    attribute_base_write(os, descriptor);
}

static void descriptor_cpfd_write(io::output_stream&     os,
                                  ble::gatt::cpfd const& descriptor)
{
    write_padding(os, descriptor_indent);
    std::size_t const written = descriptor_indent + writef(
        os, "cpfd: fmt: 0x%02x exp: %d %s",
        static_cast<unsigned int>(descriptor.format),
        static_cast<int>(descriptor.exponent),
        ble::gatt::to_string(descriptor.units));
    write_label_padding(os, written);
    attribute_base_write(os, descriptor);
}

static void descriptor_cud_write(io::output_stream&    os,
                                 ble::gatt::cud const& descriptor)
{
    write_padding(os, descriptor_indent);
    std::size_t written = descriptor_indent + writef(os, "cud: '");
    os.write(descriptor.user_string_ptr, descriptor.user_string_length);
    written += descriptor.user_string_length;
    written += writef(os, "'");
    write_label_padding(os, written);
    attribute_base_write(os, descriptor);
}

/// Descriptors without a specific writer: write the descriptor type name.
static void descriptor_write(io::output_stream&          os,
                             ble::gatt::attribute const& descriptor)
{
    write_padding(os, descriptor_indent);
    std::size_t const written = descriptor_indent + writef(
        os, "descriptor: %s", ble::gatt::to_string(descriptor.decl.attribute_type));
    write_label_padding(os, written);
    attribute_base_write(os, descriptor);
}

static void characteristic_write(io::output_stream&               os,
                                 ble::gatt::characteristic const& characteristic)
{
    std::size_t written = writef(os, "characteristic: ");
    written += uuid_write(
        os, characteristic.uuid,
        ble::gatt::to_string(static_cast<ble::gatt::characteristic_type>(
            characteristic.uuid.get_u32())));
    write_label_padding(os, written);

    attribute_base_write(os, characteristic);
    for (ble::gatt::attribute const &attribute : characteristic.descriptor_list)
    {
        os.write("\n", 1u);
        attribute_write(os, attribute);
    }
}

void attribute_write(io::output_stream& os, ble::gatt::attribute const& attribute)
{
    if (attribute.decl.attribute_type == ble::gatt::attribute_type::characteristic)
    {
        characteristic_write(
            os, static_cast<ble::gatt::characteristic const&>(attribute));
        return;
    }

    // A descriptor discovered by a GATT client is a plain descriptor_base;
    // only a typed descriptor may be cast to the class its type names.
    ble::gatt::descriptor_base const& descriptor_base =
        static_cast<ble::gatt::descriptor_base const&>(attribute);
    if (not descriptor_base.is_typed())
    {
        descriptor_write(os, attribute);
        return;
    }

    switch (attribute.decl.attribute_type)
    {
    case ble::gatt::attribute_type::cccd:
        descriptor_cccd_write(
            os, static_cast<ble::gatt::cccd const&>(attribute));
        break;
    case ble::gatt::attribute_type::cpfd:
        descriptor_cpfd_write(
            os, static_cast<ble::gatt::cpfd const&>(attribute));
        break;
    case ble::gatt::attribute_type::cud:
        descriptor_cud_write(
            os, static_cast<ble::gatt::cud const&>(attribute));
        break;
    default:
        descriptor_write(os, attribute);
        break;
    }
}

void service_write(io::output_stream& os, ble::gatt::service const& service)
{
    std::size_t written = writef(os, "service:        ");
    written += uuid_write(
        os, service.uuid,
        ble::gatt::to_string(static_cast<ble::gatt::service_type>(
            service.uuid.get_u32())));
    write_label_padding(os, written);

    os.write(" ", 1u);
    declaration_write(os, service.decl);
}

void service_container_write(io::output_stream&                  os,
                             ble::gatt::service_container const& service_container)
{
    for (auto const& node: service_container)
    {
        service_write(os, node);
        os.write("\n", 1u);
    }
}

}  // namespace gatt
}  // namespace ble
