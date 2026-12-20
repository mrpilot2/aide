# AideGroupBox

`aide::widgets::AideGroupBox` is a `QGroupBox` drawn as a titled separator: a bold title followed by a thin horizontal line, without the surrounding frame. aIDE uses it on its own settings pages; use it on yours so all sections look the same on every platform style.

**Header:** `aide/gui/widgets/aidegroupbox.hpp`

---

## Usage

```cpp
#include <aide/gui/widgets/aidegroupbox.hpp>

auto* group  = new aide::widgets::AideGroupBox(tr("Editor"), parentWidget);
auto* layout = new QFormLayout(group);
layout->addRow(tr("Tab width"), tabWidthSpinBox);
```

In Qt Designer, promote a `QGroupBox` to `aide::widgets::AideGroupBox`.

---

## Notes

- It is a `QGroupBox`, so the settings dialog's search finds its title like that of any group box.
- A checkable group box, or one with a style sheet of its own, is painted by the platform style like a plain `QGroupBox`.
