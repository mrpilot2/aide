# Quick Start

This page walks you through building a minimal aIDE application from scratch. The complete, runnable version lives in the [`demo/`](https://github.com/mrpilot2/aide/tree/main/demo) directory.

---

## 1. Set application identity

Before constructing `aide::Application`, set the Qt application metadata. aIDE uses these values as the root keys for `QSettings`, so they must be provided before any settings are read:

```cpp
#include <aide/application.hpp>

int main(int argc, char* argv[])
{
    aide::Application::setOrganizationName("MyCompany");
    aide::Application::setApplicationName("MyApp");
    aide::Application::setApplicationDisplayName("My Application");

    const aide::Application app(argc, argv);
    // ...
}
```

!!! warning
    Constructing `aide::Application` without an organization name throws `std::runtime_error`. Without an application name, Qt falls back to the executable's name, so set both.

---

## 2. Access the main window

`app.mainWindow()` returns a `shared_ptr<aide::core::MainWindowInterface>`, a `QMainWindow`. Set your central widget on it:

```cpp
#include <QLabel>
#include <aide/mainwindowinterface.hpp>

auto mainWindow = app.mainWindow();
mainWindow->setCentralWidget(
    new QLabel("Hello from aIDE!", mainWindow.get()));
```

The main window already has `File`, `View` and `Help` menus. You do not need to create them.

---

## 3. Add a settings page

Subclass `aide::core::SettingsPage`, implement the four required methods, then register it with the application's registry:

```cpp
#include <aide/settings/settingspage.hpp>
#include <aide/settings/settingspageregistry.hpp>
#include <aide/aidesettingsprovider.hpp>
#include <aide/hierarchicalid.hpp>

app.settingsPageRegistry().addPage(std::make_unique<MySettingsPage>(
    aide::HierarchicalId("My App")("Preferences"),
    aide::AideSettingsProvider::versionableSettings()));
```

The `HierarchicalId` controls where the page appears in the settings tree. See [Adding Settings Pages](../core/settings/adding-settings-pages.md) for details on implementing `SettingsPage`.

---

## 4. Extend the File menu

Use the action registry to look up an existing menu and insert an action:

```cpp
#include <QAction>
#include <QMenu>
#include <aide/aideconstants.hpp>
#include <aide/menucontainerinterface.hpp>

using aide::constants::CONSTANTS;

auto actionRegistry = app.actionRegistry();
auto fileMenuContainer =
    actionRegistry->getMenuContainer(CONSTANTS().MENU_FILE);

if (fileMenuContainer.has_value()) {
    auto* fileMenu = fileMenuContainer.value()->menu();
    auto* actionNew =
        new QAction(QObject::tr("New Project..."), fileMenu);

    // Insert before the Settings action
    fileMenu->insertAction(
        actionRegistry->action(CONSTANTS().FILE_SETTINGS).value(),
        actionNew);

    // Register so it appears in the keymap settings page
    actionRegistry->registerAction(
        actionNew,
        aide::HierarchicalId("Main Menu")("File")("New Project"));
}
```

---

## 5. Run the event loop

```cpp
return aide::Application::exec();
```

---

## Complete minimal example

```cpp
#include <QLabel>

#include <aide/application.hpp>
#include <aide/mainwindowinterface.hpp>

int main(int argc, char* argv[])
{
    aide::Application::setOrganizationName("MyCompany");
    aide::Application::setApplicationName("MyApp");
    aide::Application::setApplicationDisplayName("My Application");

    const aide::Application app(argc, argv);

    app.mainWindow()->setCentralWidget(
        new QLabel("Hello from aIDE!", app.mainWindow().get()));

    return aide::Application::exec();
}
```
