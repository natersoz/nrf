# ble/ class diagrams (Mermaid)

Mermaid `classDiagram` versions of the PlantUML diagrams in [`docs/uml`](../uml).
They cover every class and data type under `ble/` and `ble/service/`, and
render directly on GitHub and in most Markdown previewers.

The `ble_*.md` files are generated from
[`docs/uml/ble_class_diagram.puml`](../uml/ble_class_diagram.puml); edit the
PlantUML file and regenerate rather than editing them by hand:

```bash
scripts/puml_to_mermaid.py
```

| File | Contents |
|------|----------|
| [ble_class_diagram.md](ble_class_diagram.md) | All namespaces in one diagram |
| [ble_att.md](ble_att.md) | `ble::att` (ATT PDUs, UUID, error and op codes), `ble::hci`, `ble::common` |
| [ble_gap.md](ble_gap.md) | `ble::gap` and `ble::gap::security` |
| [ble_gatt.md](ble_gatt.md) | `ble::gatt` (attributes, characteristics, descriptors, services) |
| [ble_profile.md](ble_profile.md) | `ble::stack`, `ble::profile`, `ble::gatts`, `ble::gattc` |
| [ble_service.md](ble_service.md) | `ble::service` and `ble::service::custom` |
| [ble_nordic.md](ble_nordic.md) | `nordic` SoftDevice implementations |

Each per-area view contains only its own namespaces plus any external types
they derive from or contain; relationships that reach into other namespaces
are left out of that view, but every relationship appears in the full diagram.

Notes:

- Mermaid namespaces cannot contain `::`, so `ble::gap` appears as `ble_gap`.
- `‹ ›` stand in for C++ template angle brackets and `∗` for a trailing
  pointer, because Mermaid gives `< >` and a trailing `*` special meaning.
- Nested types (e.g. `connection::negotiation_state`) are linked to their
  enclosing type with a plain line labelled `nested`.
- The full diagram is close to Mermaid's 50,000-character limit, which is why
  its source is not indented. Adding much more to it will stop it rendering on
  GitHub.
