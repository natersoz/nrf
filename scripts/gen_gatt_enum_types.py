#!/usr/bin/env python3
"""
Generate ble/gatt_enum_types.h, ble/gatt_enum_types_strings.cc and
ble/gatt_appearance.h from the Bluetooth SIG Assigned Numbers YAML.

Source of truth:
    https://bitbucket.org/bluetooth-SIG/public/src/main/assigned_numbers/

    uuids/declarations.yaml         -> attribute_type      (0x28xx)
    uuids/descriptors.yaml          -> descriptor_type     (0x29xx)
    uuids/service_uuids.yaml        -> service_type        (0x18xx)
    uuids/characteristic_uuids.yaml -> characteristic_type (0x2Axx...)
    uuids/units.yaml                -> units_type          (0x27xx)
    core/formattypes.yaml           -> format
    core/appearance_values.yaml     -> appearance          (gatt_appearance.h)

Enumerator names are derived from the SIG 'id' field (or 'short_name' for
format types). NAME_OVERRIDES pins names that existed before this header was
generated, so existing code keeps compiling; ALIASES adds hand-maintained
short names (cccd, cud, ...) that are not in the SIG data.

Usage:
    scripts/gen_gatt_enum_types.py -o ble/gatt_enum_types.h \\
                                   -s ble/gatt_enum_types_strings.cc
    scripts/gen_gatt_enum_types.py --source DIR -o ... -s ...

    scripts/gen_gatt_enum_types.py -a ble/gatt_appearance.h

-o writes the header, -s the to_string() source, -a the appearance header;
with none of them the header goes to stdout.
ble/gatt_enum_types_strings.h is hand-written.

With --source, DIR holds the YAML files (flat, any layout of the two
sub-directories is accepted). Without it the files are fetched from the
SIG repository. Only the Python standard library is required.
"""

import argparse
import keyword
import os
import re
import sys
import unicodedata
import urllib.request

SIG_RAW_URL = "https://bitbucket.org/bluetooth-SIG/public/raw/main/assigned_numbers"

SOURCES = {
    "declarations":    "uuids/declarations.yaml",
    "descriptors":     "uuids/descriptors.yaml",
    "services":        "uuids/service_uuids.yaml",
    "characteristics": "uuids/characteristic_uuids.yaml",
    "units":           "uuids/units.yaml",
    "formats":         "core/formattypes.yaml",
    "appearance":      "core/appearance_values.yaml",
}

# The sources of gatt_enum_types.h and gatt_enum_types_strings.cc.
ENUM_SOURCES = ("declarations", "descriptors", "services", "characteristics",
                "units", "formats")

# C++ keywords and alternative tokens that cannot be enumerator names.
CPP_RESERVED = {
    "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor",
    "bool", "break", "case", "catch", "char", "char8_t", "char16_t",
    "char32_t", "class", "compl", "concept", "const", "consteval",
    "constexpr", "constinit", "const_cast", "continue", "co_await",
    "co_return", "co_yield", "decltype", "default", "delete", "do", "double",
    "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false",
    "float", "for", "friend", "goto", "if", "inline", "int", "long",
    "mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr",
    "operator", "or", "or_eq", "private", "protected", "public", "register",
    "reinterpret_cast", "requires", "return", "short", "signed", "sizeof",
    "static", "static_assert", "static_cast", "struct", "switch", "template",
    "this", "thread_local", "throw", "true", "try", "typedef", "typeid",
    "typename", "union", "unsigned", "using", "virtual", "void", "volatile",
    "wchar_t", "while", "xor", "xor_eq",
}

# Names used by this code base before the header was generated.
# Keyed by enum name, then by assigned value.
NAME_OVERRIDES = {
    "attribute_type": {
        0x2800: "primary_service",
        0x2801: "secondary_service",
        0x2802: "include",
        0x2803: "characteristic",
    },
    "descriptor_type": {
        0x290B: "environmental_sensing_configuration",
        0x290C: "environmental_sensing_measurement",
        0x290D: "environmental_sensing_trigger_setting",
    },
    "service_type": {
        0x1800: "generic_access",
        0x1801: "generic_attribute",
        0x1805: "current_time_service",
        0x1806: "reference_time_update_service",
        0x1807: "next_dst_change_service",
        0x180E: "phone_alert_status_service",
        0x1811: "alert_notification_service",
        0x181E: "bond_management_service",
        0x1820: "internet_protocol_support_service",
        0x1822: "pulse_oximeter_service",
        0x1825: "object_transfer_service",
        0x1827: "mesh_provisioning_service",
        0x1828: "mesh_proxy_service",
    },
    "characteristic_type": {
        0x2A2A: "ieee_11073_20601_regulatory_cert_list",
        0x2A5F: "plx_continuous_measurement_characteristic",
        0x2A67: "location_and_speed_characteristic",
        0x2A93: "sport_type_aerobic_and_anaerobic_thresholds",
        0x2A95: "two_zone_heart_rate_limit",
        0x2AA5: "bond_management_features",
    },
    "units_type": {
        0x271B: "kilogram_per_cubic_metre_concentration",
        0x272F: "degree_Celsius",
        0x2745: "watt_per_square_metre_heat_flux",
        0x274E: "coulomb_per_square_metre_electric_flux",
        0x2764: "plane_angle_minute",
        0x2765: "plane_angle_second",
        0x27AC: "degree_Fahrenheit",
        0x27B6: "watt_per_square_metre_irradiance",
        0x27B7: "per_kilogram_per_minute",
        0x27BA: "steps_per_minute",
        0x27BC: "strokes_per_minute",
        0x27BD: "kilometre_per_minute",
    },
    "appearance": {
        0x00C1: "watch_sports_watch",
        0x03C0: "human_interface_device",
        0x03C1: "hid_keyboard",
        0x03C2: "hid_mouse",
        0x03C3: "hid_joystick",
        0x03C4: "hid_gamepad",
        0x03C5: "hid_digitizer_tablet",
        0x03C6: "hid_card_reader",
        0x03C7: "hid_digital_pen",
        0x03C8: "hid_barcode_scanner",
        0x0481: "cycling_cycling_computer",
        0x0CC1: "personal_mobility_powered_wheelchair",
        0x0CC2: "personal_mobility_scooter",
        0x0D48: "insulin_pen",
        0x1441: "location_display_device",
        0x1442: "location_and_navigation_display_device",
        0x1443: "location_pod",
        0x1444: "location_and_navigation_pod",
    },
    "format": {
        0x02: "two_bit",
        0x03: "nibble",
        0x16: "SFLOAT",
        0x17: "FLOAT",
        0x18: "duint16",
        0x1B: "opaque_struct",
    },
}

# Additional names for the same value; not part of the SIG data.
ALIASES = {
    "attribute_type": {
        0x2901: ["cud"],
        0x2902: ["cccd"],
        0x2903: ["sccd"],
        0x2904: ["cpfd"],
    },
    "descriptor_type": {
        0x2902: ["cccd"],
        0x2903: ["sccd"],
        0x2904: ["cpfd"],
    },
    "characteristic_type": {
        0x2A04: ["ppcp"],
    },
    "units_type": {
        0x2782: ["ngstrm"],     # Spelling used before ASCII folding of 'angstrom'.
    },
    "appearance": {
        0x03C0: ["hid"],
    },
}

# Values the SIG has withdrawn from the assigned numbers. Kept so that
# existing code (e.g. gatt_enum_types_strings.cc) keeps compiling.
WITHDRAWN = {
    "characteristic_type": {
        0x2A0B: "exact_time_100",
        0x2A10: "secondary_time_zone",
        0x2A15: "time_broadcast",
        0x2A1A: "battery_power_state",
        0x2A1B: "battery_level_state",
        0x2A1F: "temperature_celsius",
        0x2A20: "temperature_fahrenheit",
        0x2A2F: "position_2d",
        0x2A30: "position_3d",
        0x2A3A: "removable",
        0x2A3B: "service_required",
        0x2A3C: "scientific_temperature_celsius",
        0x2A3D: "string",
        0x2A3E: "network_availability",
        0x2A56: "digital",
        0x2A57: "digital_output",
        0x2A58: "analog",
        0x2A59: "analog_output",
        0x2A62: "pulse_oximetry_control_point",
    },
    "appearance": {
        0x1640: "generic_environmental_sensor",
    },
}
WITHDRAWN_COMMENT = "Withdrawn from the SIG assigned numbers; kept for compatibility."

# Aliases that to_string() prints instead of the full name for their value.
STRING_ALIASES = {
    "attribute_type":      {"cccd", "sccd", "cpfd"},
    "descriptor_type":     {"cccd", "sccd", "cpfd"},
    "characteristic_type": {"ppcp"},
}


def read_source(key, source_dir):
    rel = SOURCES[key]
    if source_dir:
        for path in (os.path.join(source_dir, rel),
                     os.path.join(source_dir, os.path.basename(rel))):
            if os.path.exists(path):
                with open(path, encoding="utf-8") as f:
                    return f.read()
        sys.exit(f"error: {os.path.basename(rel)} not found in {source_dir}")
    url = f"{SIG_RAW_URL}/{rel}"
    with urllib.request.urlopen(url, timeout=30) as resp:
        return resp.read().decode("utf-8")


def parse_yaml_list(text):
    """
    Parse the SIG assigned-numbers YAML: one top-level key holding a list of
    flat 'key: value' mappings. Avoids a PyYAML dependency.
    """
    items = []
    item = None
    for line in text.splitlines():
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        if not line[0].isspace():
            continue  # top-level key, e.g. 'uuids:'
        if stripped.startswith("- "):
            item = {}
            items.append(item)
            stripped = stripped[2:].strip()
        if item is None:
            continue
        key, sep, value = stripped.partition(":")
        if not sep:
            continue
        value = value.strip()
        if len(value) >= 2 and value[0] == value[-1] and value[0] in "\"'":
            value = value[1:-1]
        item[key.strip()] = value
    return items


def parse_appearance_yaml(text):
    """
    Parse core/appearance_values.yaml: a list of categories, each with a
    'category' number, a 'name' and an optional 'subcategory' list of
    'value' and 'name'. Returns [(category, name, [(value, name), ...])].
    """
    categories = []
    category = None
    subcategory = None
    for line in text.splitlines():
        stripped = line.strip()
        if not stripped or stripped.startswith("#") or not line[0].isspace():
            continue
        key, _, value = stripped.lstrip("- ").partition(":")
        value = value.strip()
        if len(value) >= 2 and value[0] == value[-1] and value[0] in "\"'":
            value = value[1:-1]
        if stripped.startswith("- category:"):
            category = [int(value, 16), None, []]
            categories.append(category)
            subcategory = None
        elif stripped.startswith("- value:"):
            subcategory = [int(value, 16), None]
            category[2].append(subcategory)
        elif key == "name":
            (subcategory if subcategory is not None else category)[1] = value
    return [(c, n, [tuple(s) for s in subs]) for c, n, subs in categories]


def ascii_text(text):
    """Fold text to ASCII: the source files are ASCII only."""
    return unicodedata.normalize("NFKD", text).encode("ascii", "ignore").decode()


def identifier(text):
    text = ascii_text(text)
    name = re.sub(r"[^0-9A-Za-z]+", "_", text).strip("_").lower()
    if not name:
        raise ValueError(f"cannot form an identifier from '{text}'")
    if name[0].isdigit():
        name = "_" + name
    if name in CPP_RESERVED or keyword.iskeyword(name):
        name += "_"
    return name


def entries_from_uuids(items, id_prefix, value_range=None):
    """Return a list of (value, derived_name, qualified_name, comment)."""
    out = []
    for it in items:
        value = int(it["uuid"], 16)
        if value_range and not (value_range[0] <= value <= value_range[1]):
            continue
        sig_id = it.get("id", "")
        if sig_id.startswith(id_prefix):
            parts = sig_id[len(id_prefix):].split(".")
        else:
            parts = [it["name"]]
        out.append((value, identifier(parts[-1]), identifier("_".join(parts)),
                    sig_id or it["name"]))
    return out


def entries_from_formats(items):
    out = [(0x00, "rfu", "rfu", "Reserved for Future Use")]
    for it in items:
        value = int(it["value"], 16)
        name = it["short_name"]
        out.append((value, identifier(name), identifier(name),
                    it.get("description", name)))
    return out


def entries_from_appearance(categories):
    """
    Return a list of (value, derived_name, qualified_name, comment).
    A category is 'generic_<category>' (0 is 'unknown'); a subcategory is
    '<category>_<subcategory>', with the category's words removed from the
    subcategory name: 'Ear Thermometer' -> 'thermometer_ear'.
    The value is the category in bits [15:6] and the subcategory in [5:0].
    """
    out = []
    for category, cat_name, subcategories in categories:
        base = category << 6
        cat_id = identifier(cat_name)
        name = "unknown" if base == 0 else f"generic_{cat_id}"
        out.append((base, name, name, cat_name))
        for value, sub_name in subcategories:
            short = re.sub(re.escape(cat_name), "", sub_name, flags=re.IGNORECASE)
            short = short if re.search(r"[0-9A-Za-z]", short) else sub_name
            out.append((base | value, f"{cat_id}_{identifier(short).lstrip('_')}",
                        f"{cat_id}_{identifier(sub_name).lstrip('_')}",
                        f"{cat_name}: {sub_name}"))
    return out


def resolve_names(enum_name, entries):
    """
    Apply overrides; on a name collision use the qualified (dotted id) name.
    Returns a list of (name, value, comment) in value order, aliases included.
    """
    overrides = NAME_OVERRIDES.get(enum_name, {})
    aliases = ALIASES.get(enum_name, {})

    sig_values = {v for v, *_ in entries}
    for value, name in WITHDRAWN.get(enum_name, {}).items():
        if value in sig_values:
            sys.exit(f"error: {enum_name}: 0x{value:04X} is back in the SIG "
                     f"data; remove it from WITHDRAWN")
        entries = entries + [(value, name, name, WITHDRAWN_COMMENT)]

    counts = {}
    for value, derived, _, _ in entries:
        name = overrides.get(value, derived)
        counts[name] = counts.get(name, 0) + 1

    resolved = []
    used = set()
    for value, derived, qualified, comment in sorted(entries):
        name = overrides.get(value)
        if name is None:
            name = derived if counts[derived] == 1 else qualified
        if name in used:
            sys.exit(f"error: {enum_name}: duplicate enumerator '{name}' "
                     f"(0x{value:04X}); add a NAME_OVERRIDES entry")
        used.add(name)
        resolved.append((name, value, comment))
        for alias in aliases.get(value, []):
            if alias in used:
                sys.exit(f"error: {enum_name}: alias '{alias}' collides")
            used.add(alias)
            resolved.append((alias, value, None))

    unknown = (set(overrides) | set(aliases)) - {v for v, *_ in entries}
    if unknown:
        values = ", ".join(f"0x{v:04X}" for v in sorted(unknown))
        sys.exit(f"error: {enum_name}: overrides/aliases for values not in "
                 f"the SIG data: {values}")
    return resolved


def format_enum(enum_name, underlying, doc, entries, trailer=None,
                name_width=44, hex_digits=4):
    lines = ["/**", f" * @enum ble::gatt::{enum_name}"]
    lines += [f" * {l}" if l else " *" for l in doc]
    lines.append(" */")
    lines.append(f"enum class {enum_name}" + (f" : {underlying}" if underlying else ""))
    lines.append("{")
    comment_column = 4 + name_width + len("= 0x,") + hex_digits + 3
    for name, value, comment in entries:
        lhs = f"    {name:<{name_width - 1}} = 0x{value:0{hex_digits}X},"
        if comment:
            lhs = f"{lhs:<{comment_column - 1}} ///< {ascii_text(comment)}"
        lines.append(lhs.rstrip())
    if trailer:
        lines.append("")
        lines += trailer
    lines.append(f"}}; // enum class ble::gatt::{enum_name}")
    return "\n".join(lines)


def enum_specs(source_dir):
    """
    Read the SIG data and return one dict per enum:
        name, underlying, doc, entries [(name, value, comment)], and the
        optional keys trailer, name_width, hex_digits, strings.
    'strings' marks the enums that get a to_string() in the strings file.
    """
    data = {k: parse_yaml_list(read_source(k, source_dir)) for k in ENUM_SOURCES}

    attribute_entries = (
        entries_from_uuids(data["declarations"], "org.bluetooth.attribute.") +
        entries_from_uuids(data["descriptors"], "org.bluetooth.descriptor.",
                           value_range=(0x2900, 0x2905)))

    return [
        dict(name="attribute_type", underlying="uint16_t", strings=True,
             doc=["GATT attribute types: declarations and the GATT-defined descriptors.",
                  "@see Bluetooth Core Specification, Volume 3, Part G, Section 3.4",
                  f"Source: {SIG_RAW_URL}/{SOURCES['declarations']}",
                  f"        {SIG_RAW_URL}/{SOURCES['descriptors']} [0x2900 : 0x2905]"],
             entries=resolve_names("attribute_type", attribute_entries),
             trailer=[
                 "    undefined                                   = 0x0000,   "
                 "///< Not part of the bluetooth specification.",
                 "                                                            "
                 "///< Used to signify that the attribute type has not yet been determined.",
             ],
             undefined="undefined"),
        dict(name="descriptor_type", underlying="uint16_t", strings=True,
             doc=[f"Source: {SIG_RAW_URL}/{SOURCES['descriptors']}",
                  "",
                  "@note [0x2900 : 0x2905] are also in attribute_type."],
             entries=resolve_names("descriptor_type",
                                   entries_from_uuids(data["descriptors"],
                                                      "org.bluetooth.descriptor."))),
        dict(name="service_type", underlying="uint16_t", strings=True,
             doc=[f"Source: {SIG_RAW_URL}/{SOURCES['services']}"],
             entries=resolve_names("service_type",
                                   entries_from_uuids(data["services"],
                                                      "org.bluetooth.service."))),
        dict(name="characteristic_type", underlying="uint16_t", strings=True,
             doc=[f"Source: {SIG_RAW_URL}/{SOURCES['characteristics']}"],
             entries=resolve_names("characteristic_type",
                                   entries_from_uuids(data["characteristics"],
                                                      "org.bluetooth.characteristic."))),
        dict(name="units_type", underlying="uint16_t", strings=True,
             doc=[f"Source: {SIG_RAW_URL}/{SOURCES['units']}"],
             entries=resolve_names("units_type",
                                   entries_from_uuids(data["units"],
                                                      "org.bluetooth.unit."))),
        dict(name="format", underlying=None,
             doc=["Characteristic Presentation Format, Format field.",
                  "@see Bluetooth Core Specification, Volume 3, Part G, Section 3.3.3.5.2",
                  f"Source: {SIG_RAW_URL}/{SOURCES['formats']}"],
             entries=resolve_names("format", entries_from_formats(data["formats"])),
             name_width=24, hex_digits=2),
    ]


REGENERATE = ("scripts/gen_gatt_enum_types.py -o ble/gatt_enum_types.h "
              "-s ble/gatt_enum_types_strings.cc")
REGENERATE_APPEARANCE = "scripts/gen_gatt_enum_types.py -a ble/gatt_appearance.h"


def file_banner(file_name, description, regenerate=REGENERATE):
    return [
        "/**",
        f" * @file {file_name}",
        f" * {description}",
        " *",
        " * GENERATED FILE - DO NOT EDIT.",
        f" * Regenerate with: {regenerate}",
        f" * Source: {SIG_RAW_URL}",
        " */",
        "",
    ]


def header_text(specs):
    enums = [format_enum(s["name"], s["underlying"], s["doc"], s["entries"],
                         trailer=s.get("trailer"),
                         name_width=s.get("name_width", 44),
                         hex_digits=s.get("hex_digits", 4))
             for s in specs]
    head = file_banner("gatt_enum_types.h",
                       "GATT assigned numbers from the Bluetooth SIG.") + [
        "#pragma once",
        "#include <cstdint>",
        "",
        "namespace ble",
        "{",
        "namespace gatt",
        "{",
        "",
        "",
    ]
    footer = ["", "} // namespace gatt", "} // namespace ble", ""]
    return "\n".join(head) + "\n\n".join(enums) + "\n" + "\n".join(footer)


def format_to_string(spec):
    """
    One case per value: a switch cannot repeat a value. The case label and
    the returned string are the value's first name, unless one of its
    aliases is listed in STRING_ALIASES.
    """
    enum_name = spec["name"]
    preferred = STRING_ALIASES.get(enum_name, set())
    by_value = {}
    for name, value, _ in spec["entries"]:
        if value not in by_value or name in preferred:
            by_value[value] = name

    lines = [f"char const* to_string(ble::gatt::{enum_name} {enum_name})",
             "{",
             f"    switch ({enum_name})",
             "    {"]
    for value in sorted(by_value):
        name = by_value[value]
        lines.append(f"    case {enum_name}::{name}:")
        lines.append(f'        return "{name}";')
    if spec.get("undefined"):
        lines.append("")
        lines.append(f"    case {enum_name}::{spec['undefined']}:")
    lines += ["    default:",
              "        break;",
              "    }",
              f'    return "{enum_name} undefined";',
              "}"]
    return "\n".join(lines)


def strings_text(specs):
    funcs = [format_to_string(s) for s in specs if s.get("strings")]
    head = file_banner("gatt_enum_types_strings.cc",
                       "to_string() for the enums in gatt_enum_types.h.") + [
        '#include "gatt_enum_types_strings.h"',
        "",
        "namespace ble",
        "{",
        "namespace gatt",
        "{",
        "",
        "",
    ]
    footer = ["", "} // namespace gatt", "} // namespace ble", ""]
    return "\n".join(head) + "\n\n".join(funcs) + "\n" + "\n".join(footer)


def appearance_text(source_dir):
    categories = parse_appearance_yaml(read_source("appearance", source_dir))
    entries = resolve_names("appearance", entries_from_appearance(categories))
    name_width = max(len(name) for name, _, _ in entries) + 2
    enum = format_enum(
        "appearance", "uint16_t",
        ["The external appearance of the device: the GAP Appearance",
         "characteristic 0x2A01 and the advertising data Appearance.",
         "A category in bits [15:6] and a subcategory in bits [5:0]; the",
         "generic_ value of a category has subcategory 0.",
         "@see Bluetooth SIG Assigned Numbers, 2.6 Appearance Values",
         f"Source: {SIG_RAW_URL}/{SOURCES['appearance']}"],
        entries, name_width=name_width)
    head = file_banner("ble/gatt_appearance.h",
                       "GAP Appearance values from the Bluetooth SIG.",
                       REGENERATE_APPEARANCE) + [
        "#pragma once",
        "#include <cstdint>",
        "",
        "namespace ble",
        "{",
        "namespace gatt",
        "{",
        "",
    ]
    footer = ["", "} // namespace gatt", "} // namespace ble", ""]
    return "\n".join(head) + enum + "\n" + "\n".join(footer)


def write(path, text):
    if path in (None, "-"):
        sys.stdout.write(text)
    else:
        with open(path, "w", encoding="utf-8") as f:
            f.write(text)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[1])
    parser.add_argument("--source", metavar="DIR",
                        help="directory holding the SIG YAML files "
                             "(default: fetch from the SIG repository)")
    parser.add_argument("-o", "--output", metavar="FILE",
                        help="output header (default: stdout unless -s is given)")
    parser.add_argument("-s", "--strings", metavar="FILE",
                        help="also write the to_string() source file")
    parser.add_argument("-a", "--appearance", metavar="FILE",
                        help="write the appearance header")
    args = parser.parse_args()

    if args.appearance:
        write(args.appearance, appearance_text(args.source))
    if args.output or args.strings or not args.appearance:
        specs = enum_specs(args.source)
        if args.output or not args.strings:
            write(args.output, header_text(specs))
        if args.strings:
            write(args.strings, strings_text(specs))


if __name__ == "__main__":
    main()
