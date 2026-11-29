#!/usr/bin/env python3
"""
Generate the Mermaid class diagrams in docs/mermaid/ from the PlantUML class
diagram docs/uml/ble_class_diagram.puml.

The PlantUML file is the source of truth. This script writes one Markdown file
per view (a heading, a conventions paragraph and a ```mermaid block):

    ble_class_diagram.md    every namespace
    ble_att.md              ble::att, ble::hci, ble::common
    ble_gap.md              ble::gap, ble::gap::security
    ble_gatt.md             ble::gatt
    ble_profile.md          ble (stack), ble::profile, ble::gatts, ble::gattc
    ble_service.md          ble::service, ble::service::custom
    ble_nordic.md           nordic

A view holds the elements of its namespaces plus any external types they link
to; relationships whose ends fall in different views appear only in the full
diagram. docs/mermaid/README.md is hand-written.

Usage:
    scripts/puml_to_mermaid.py
    scripts/puml_to_mermaid.py -i docs/uml/ble_class_diagram.puml -o docs/mermaid

Only the subset of PlantUML used by ble_class_diagram.puml is understood:
packages, quoted-label element declarations with an alias ('class "x" as y'),
member bodies, 'note <side> of', and alias-to-alias relationships. Anything
else is reported on stderr as unparsed.

Mermaid gives some characters special meaning, so the output substitutes:
    < >         -> ‹ ›    (C++ template brackets)
    << >>       -> « »    (stereotypes inside member text)
    trailing *  -> ∗      (Mermaid reads a final '*' as the abstract marker)
    ( ) in enum values -> [ ]  (parentheses would make a member a method)
    ble::gap    -> ble_gap (namespace names cannot contain '::')

Mermaid, and GitHub, refuse diagrams over 50,000 characters. The full diagram
is therefore written without indentation; the script warns when any diagram
exceeds the limit.

Only the Python standard library is required.
"""

import argparse
import re
import sys
from pathlib import Path

MERMAID_MAX_TEXT_SIZE = 50000

DECL_RE = re.compile(
    r'^\s*(abstract class|class|struct|enum|interface)\s+"([^"]+)"\s+as\s+(\w+)'
    r'(?:\s+<<([^>]+)>>)?\s*(\{)?\s*$')
PACKAGE_RE = re.compile(r'^package\s+"([^"]+)"')
NOTE_RE = re.compile(r'^note \w+ of (\w+)$')
RELATION_RE = re.compile(
    r'^(\w+)\s+("[^"]*"\s+)?([<|*o+.\-]+[|>]?)\s+("[^"]*"\s+)?(\w+)(?:\s*:\s*(.*))?$')
IGNORED_PREFIXES = ("'", "@", "skinparam", "set ", "hide ",
                    "BackgroundColor", "BorderColor", "FontColor")

ALL_PACKAGES = [
    "external", "ble::att", "ble::hci", "ble::common", "ble", "ble::gap",
    "ble::gap::security", "ble::gatt", "ble::profile", "ble::gatts",
    "ble::gattc", "ble::service", "ble::service::custom", "nordic",
]

CONVENTIONS = (
    "Conventions: deleted copy/move constructors and assignment operators are "
    "omitted (unless tagged `copyable`, every class is non-copyable); long "
    "parameter lists are elided as `(...)`; very large enums show a sample of "
    "values plus a count; `‹ ›` stands for C++ template angle brackets and `∗` "
    "for a trailing pointer; grey boxes are types from outside `ble/`.")

# (file stem, title, packages, introduction)
VIEWS = [
    ("ble_class_diagram", "ble/ class diagram (all namespaces)", ALL_PACKAGES,
     "Every class and data type under `ble/` and `ble/service/`. "
     "This diagram is large; the per-area views listed in README.md are "
     "easier to read."),
    ("ble_att", "ble::att, ble::hci and ble::common",
     ["ble::att", "ble::hci", "ble::common"], ""),
    ("ble_gap", "ble::gap and ble::gap::security",
     ["ble::gap", "ble::gap::security"], ""),
    ("ble_gatt", "ble::gatt", ["ble::gatt"], ""),
    ("ble_profile", "ble::stack, ble::profile, ble::gatts and ble::gattc",
     ["ble", "ble::profile", "ble::gatts", "ble::gattc"], ""),
    ("ble_service", "ble::service and ble::service::custom",
     ["ble::service", "ble::service::custom"], ""),
    ("ble_nordic", "nordic (Nordic SoftDevice implementations)",
     ["nordic"], ""),
]


class Diagram:
    """The elements, relationships and notes read from a PlantUML file."""

    def __init__(self):
        self.elements = {}     # alias -> dict(kind, label, alias, stereo, pkg, body)
        self.order = []        # aliases in declaration order
        self.relations = []    # (a, card_a, op, card_b, b, label)
        self.notes = []        # (alias, [lines])


def parse_puml(lines):
    diagram = Diagram()
    package = None
    element = None
    note = None

    for raw in lines:
        line = raw.rstrip()
        s = line.strip()

        if note is not None:
            if s == "end note":
                diagram.notes.append(note)
                note = None
            else:
                note[1].append(s)
            continue
        if element is not None:
            if s == "}":
                element = None
            else:
                element["body"].append(s)
            continue
        if not s or s.startswith(IGNORED_PREFIXES):
            continue
        if s == "}":
            package = None
            continue

        m = PACKAGE_RE.match(s)
        if m:
            package = m.group(1)
            continue

        m = DECL_RE.match(line)
        if m:
            kind, label, alias, stereo, brace = m.groups()
            element = dict(kind=kind, label=label, alias=alias, stereo=stereo,
                           pkg=package, body=[])
            diagram.elements[alias] = element
            diagram.order.append(alias)
            if not brace:
                element = None
            continue

        m = NOTE_RE.match(s)
        if m:
            note = (m.group(1), [])
            continue

        m = RELATION_RE.match(s)
        if m and m.group(1) in diagram.elements and m.group(5) in diagram.elements:
            diagram.relations.append(m.groups())
            continue

        print(f"unparsed: {s}", file=sys.stderr)

    return diagram


def escape(text):
    """Make free text safe for Mermaid class members and labels."""
    text = text.replace("<<", "«").replace(">>", "»")
    return text.replace("<", "‹").replace(">", "›")


def convert_member(s, kind):
    """Convert one PlantUML member line; return None to drop it."""
    if s in ("--", "=="):
        return None
    m = re.match(r"^\.\.\s*(.*?)\s*\.\.$", s)
    if m:
        return escape("‥ " + m.group(1) + " ‥") if m.group(1) else None

    static = abstract = False
    if s.startswith("{static}"):
        static, s = True, s[len("{static}"):].strip()
    if s.startswith("{abstract}"):
        abstract, s = True, s[len("{abstract}"):].strip()
    if s.startswith("+{abstract}"):
        abstract, s = True, "+" + s[len("+{abstract}"):].strip()

    if kind == "enum":
        return escape(s.replace("(", "[").replace(")", "]"))

    if re.search(r"\w\(.*\)", s):
        # "name(args) : ret"  ->  "name(args) ret"
        head, _, tail = s.rpartition(")")
        tail = tail.strip()
        if tail.startswith(":"):
            tail = tail[1:].strip()
        s = escape(head + ")" + ((" " + tail) if tail else ""))
        s = re.sub(r"\*$", "∗", s)
        if abstract:
            s += "*"
        elif static:
            s += "$"
        return s

    s = re.sub(r"\*$", "∗", escape(s))
    if static:
        s += "$"
    return s


def annotation(element):
    base = {"abstract class": "abstract", "interface": "interface",
            "enum": "enumeration", "struct": "struct", "class": None}[element["kind"]]
    parts = [p for p in (base, element["stereo"]) if p and p != "Frame"]
    return " · ".join(parts) if parts else None


def namespace_name(package):
    return package.replace("::", "_")


def render_view(diagram, title, packages, intro, compact):
    elements = diagram.elements
    keep = {a for a in diagram.order if elements[a]["pkg"] in packages}
    if "external" not in packages:
        keep |= {end for r in diagram.relations
                 if r[0] in keep or r[4] in keep
                 for end in (r[0], r[4])
                 if elements[end]["pkg"] == "external"}
    relations = [r for r in diagram.relations if r[0] in keep and r[4] in keep]

    out = ["classDiagram"]
    used_packages = []
    for alias in diagram.order:
        if alias in keep and elements[alias]["pkg"] not in used_packages:
            used_packages.append(elements[alias]["pkg"])

    for package in used_packages:
        out.append(f"namespace {namespace_name(package)} {{")
        for alias in diagram.order:
            e = elements[alias]
            if alias not in keep or e["pkg"] != package:
                continue
            label = escape(e["label"]).replace('"', "'")
            out.append(f'    class {alias}["{label}"] {{')
            ann = annotation(e)
            if ann:
                out.append(f"        <<{ann}>>")
            for line in e["body"]:
                m = convert_member(line, e["kind"])
                if m:
                    out.append(f"        {m}")
            out.append("    }")
        out.append("}")
    out.append("")

    for a, card_a, op, card_b, b, label in relations:
        if op == "+--":
            op, label = "--", "nested" + (" " + label if label else "")
        parts = [a]
        if card_a:
            parts.append(card_a.strip())
        parts.append(op)
        if card_b:
            parts.append(card_b.strip())
        parts.append(b)
        line = " ".join(parts)
        if label:
            line += " : " + escape(label)
        out.append(line)

    for target, lines in diagram.notes:
        if target in keep:
            out.append(f'note for {target} "{" ".join(lines)}"')

    external = [a for a in diagram.order
                if a in keep and elements[a]["pkg"] == "external"]
    if external:
        out.append("")
        out.append("classDef external fill:#eeeeee,stroke:#999999,color:#666666")
        out.append('cssClass "' + ",".join(external) + '" external')

    if compact:
        out = [line.strip() for line in out]

    body = "\n".join(out) + "\n"
    if len(body) > MERMAID_MAX_TEXT_SIZE:
        print(f"warning: {title}: {len(body)} characters exceeds Mermaid's "
              f"{MERMAID_MAX_TEXT_SIZE} limit and will not render on GitHub",
              file=sys.stderr)

    return "\n".join([f"# {title}", "", intro, "", "```mermaid", body + "```", ""])


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[1])
    parser.add_argument("-i", "--input", type=Path,
                        default=Path("docs/uml/ble_class_diagram.puml"),
                        help="PlantUML class diagram (default: %(default)s)")
    parser.add_argument("-o", "--output-dir", type=Path,
                        default=Path("docs/mermaid"),
                        help="directory for the Markdown files (default: %(default)s)")
    args = parser.parse_args()

    diagram = parse_puml(args.input.read_text().splitlines())
    args.output_dir.mkdir(parents=True, exist_ok=True)

    for stem, title, packages, intro in VIEWS:
        intro = (intro + " " if intro else "") + CONVENTIONS
        text = render_view(diagram, title, packages, intro,
                           compact=packages is ALL_PACKAGES)
        (args.output_dir / f"{stem}.md").write_text(text)

    print(f"{len(diagram.elements)} elements, {len(diagram.relations)} relations, "
          f"{len(diagram.notes)} notes -> {args.output_dir}/", file=sys.stderr)


if __name__ == "__main__":
    main()
