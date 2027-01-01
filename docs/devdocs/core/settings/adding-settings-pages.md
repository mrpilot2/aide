# Adding Settings Pages

The aIDE settings dialog uses a tree structure where each node is a settings page. You add your own pages by subclassing `aide::core::SettingsPage` and registering them with the application's `SettingsPageRegistry`, `app.settingsPageRegistry()`.

**Headers:**  
- `aide/settings/settingspage.hpp`  
- `aide/settings/settingspageregistry.hpp`

---

## Implementing a SettingsPage

Subclass `aide::core::SettingsPage` and implement the four pure virtual methods:

```cpp
#include <memory>
#include <utility>

#include <QFormLayout>
#include <QSpinBox>
#include <QWidget>

#include <aide/settings/settingspage.hpp>
#include <aide/settingsinterface.hpp>

class MySettingsPage : public aide::core::SettingsPage
{
public:
    MySettingsPage(aide::HierarchicalId group,
                   std::shared_ptr<aide::SettingsInterface> settings)
        : SettingsPage(std::move(group))
        , m_settings(std::move(settings))
    {}

    // Return the widget to display in the settings dialog.
    QWidget* widget() override
    {
        if (m_widget == nullptr) { createWidget(); }
        return m_widget;
    }

    // Return true if the fields differ from the stored settings.
    bool isModified() const override
    {
        return m_widget != nullptr && m_spinBox->value() != storedValue();
    }

    // Discard user changes and reload from settings. The dialog calls this
    // before widget(), so make sure the widget exists.
    void reset() override
    {
        if (m_widget == nullptr) { createWidget(); }
        m_spinBox->setValue(storedValue());
    }

    // Persist user changes to settings.
    void apply() override
    {
        m_settings->setValue(key(), m_spinBox->value());
    }

private:
    static aide::HierarchicalId key()
    {
        return aide::HierarchicalId("MyApp")("someKey");
    }

    int storedValue() const { return m_settings->value(key(), 0).toInt(); }

    void createWidget()
    {
        m_widget     = new QWidget; // the settings dialog reparents it
        m_spinBox    = new QSpinBox(m_widget);
        auto* layout = new QFormLayout(m_widget);
        layout->addRow(QObject::tr("Some value"), m_spinBox);
    }

    std::shared_ptr<aide::SettingsInterface> m_settings;
    QWidget*  m_widget{nullptr};
    QSpinBox* m_spinBox{nullptr};
};
```

If the page itself needs signals, slots or `tr()`, derive from `QObject` too (first) and add `Q_OBJECT`, as the demo's page does.

### SettingsPage contract

| Method | When called | Expected behaviour |
|---|---|---|
| `reset()` | For every page each time the dialog opens, **before** `widget()`; when the user clicks Reset; on Cancel if the page is modified | Create the widget if needed and reload all fields from the settings store |
| `widget()` | For every page each time the dialog opens, and when the user selects the page | Return the page widget (create it on first call) |
| `isModified()` | Whenever the user changes a control on a page, and before applying or resetting | Return `true` if the user has unsaved changes |
| `apply()` | On Apply or OK, for modified pages only | Write all fields to the settings store |

### Optional overrides

| Method | Default | Override to |
|---|---|---|
| `groupTitles()` | the raw `HierarchicalId` levels | show translated titles in the tree: return one `tr()`'d title per level. Pages sharing a level must translate it the same way |
| `helpTopicId()` | no topic | enable the dialog's Help button for the page (see [Help API](../../help/index.md#settings-pages)) |
| `matches()`, `score()`, `highlight()` | search the text of the page's labels, buttons, check boxes and group boxes | make custom content findable through the dialog's search field |

---

## Setting the page's position in the tree

The `HierarchicalId` passed to the `SettingsPage` constructor controls where the page appears in the settings tree. Each level becomes a tree node:

```
HierarchicalId("My App")("Editor")("Fonts")
```

produces:

```
My App
└── Editor
    └── Fonts   ← your page
```

You can register multiple pages under the same parent:

```cpp
// const, so that addLevel() returns a new ID instead of changing the base
const auto editorBase = aide::HierarchicalId("My App")("Editor");

app.settingsPageRegistry().addPage(std::make_unique<FontsPage>(
    editorBase.addLevel("Fonts"), settings));

app.settingsPageRegistry().addPage(std::make_unique<ColorsPage>(
    editorBase.addLevel("Colors"), settings));
```

---

## Registering the page

Call `addPage()` on `app.settingsPageRegistry()` after constructing `aide::Application`:

```cpp
#include <aide/settings/settingspageregistry.hpp>
#include <aide/aidesettingsprovider.hpp>

app.settingsPageRegistry().addPage(std::make_unique<MySettingsPage>(
    aide::HierarchicalId("My App")("Preferences"),
    aide::AideSettingsProvider::versionableSettings()));
```

Each page needs its own `HierarchicalId`: registering a second page under the same one throws `std::invalid_argument`.

!!! tip
    Pass `AideSettingsProvider::versionableSettings()` for user preferences and `unversionableSettings()` for machine-specific UI state. See [The two settings stores](settings-interface.md#the-two-settings-stores).

Pages can be added at any time. If the Settings dialog is open, the new page appears in its page tree at once.

## Removing a page

`removePage()` takes the page's `HierarchicalId` and returns `false` if no page is registered under it:

```cpp
app.settingsPageRegistry().removePage(aide::HierarchicalId("My App")("Preferences"));
```

If the Settings dialog is open, the page leaves its tree at once. If that page was selected, the dialog selects the page that followed it in the tree, or else the page before it. Unapplied changes on a removed page are dropped. If a page's `apply()` removes other pages while the user presses Apply or OK, those pages are skipped. The Plugins page (`CONSTANTS().SETTINGS_PLUGINS`) is applied after all others, because applying it can stop a plugin and remove the plugin's own page. Expanded groups in the page tree stay expanded.

The registry emits `pageAdded` and `pageRemoved` for each change.

A [Plugin](../../plugins/index.md) adds its pages through `PluginContext::settingsPages()`, whose `addPage()` returns `false` where `SettingsPageRegistry::addPage()` throws. aIDE removes them when the Plugin stops, also from an open Settings dialog (see [Plugin Context](../../plugins/writing-a-plugin.md#plugin-context)).

---

## Using a Qt Designer `.ui` file

The demo application uses a `.ui` file for its settings page widget. The pattern is:

```cpp
#include "ui_mysettingspage.h"

// Called by widget() and reset() while m_widget is null.
void MySettingsPage::createWidget()
{
    m_ui     = std::make_unique<Ui::MySettingsPage>();
    m_widget = new QWidget;
    m_ui->setupUi(m_widget);
}
```

See [`demo/src/demosettingspage.cpp`](https://github.com/mrpilot2/aide/blob/main/demo/src/demosettingspage.cpp) for a complete working example.
