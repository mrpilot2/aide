# SearchLineEdit

`aide::widgets::SearchLineEdit` is a `QLineEdit` subclass that highlights substrings within the input text and offers a dropdown with recent searches. [`SearchFilterWidget`](search-filter-widget.md) uses it to mark column names, but is available independently for any text input where tag-based highlighting is useful.

**Header:** `aide/gui/widgets/searchlineedit.hpp`

---

## Usage

```cpp
#include <aide/gui/widgets/searchlineedit.hpp>

auto* lineEdit = new aide::widgets::SearchLineEdit(parentWidget);
lineEdit->setTags({"error", "warning"});
```

---

## API

### `setTags(QList<QString> tags)`

Specifies the list of substrings to highlight in the line edit's text. Each occurrence of any tag in the current text is drawn with a rounded highlight rectangle.

```cpp
lineEdit->setTags({"TODO", "FIXME", "HACK"});
```

The default highlight colour is a semi-transparent teal (`rgba(0, 96, 100, 150)`). This is a compile-time constant; to change it, subclass `SearchLineEdit` and override `paintEvent`.

Passing an empty list removes all highlights.

### `setHistory(const QStringList& entries)`

Sets the entries of the history dropdown, shown in the order given (most recent first). The user opens it with the search icon at the start of the field; it never opens while typing. The widget doesn't record searches itself: call `setHistory()` again when your history changes.

### `showHistory()` and `triggerSearch(const QString& pattern)`

Slots. `showHistory()` opens the dropdown, unless the history is empty. `triggerSearch()` sets the text and emits `returnPressed()`, as if the user had typed the pattern and pressed Enter; picking a history entry calls it.

`historyAction()` and `historyCompleter()` give access to the search icon's action and the dropdown.

---

## Notes

- Highlighting is redrawn on every `paintEvent`. For very long strings with many tags, performance is proportional to the number of character comparisons, but this is negligible for typical line-edit lengths.
- The highlight uses rounded rectangles with a 5 px corner radius.
- Tag matching is case-insensitive and substring-based, not regex-based.
