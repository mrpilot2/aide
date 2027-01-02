# Main Window

aIDE provides a pre-built `QMainWindow` with a standard menu bar. You access it via `app.mainWindow()` and set your application's central widget on it.

---

## Accessing the main window

```cpp
#include <aide/mainwindowinterface.hpp>

auto mainWindow = app.mainWindow();  // shared_ptr<aide::core::MainWindowInterface>
```

`MainWindowInterface` derives from `QMainWindow` and adds Banners (`addBanner()`, `removeBanner()`) and the notification log view (`notificationLogView()`); see [Notifications](../core/notifications.md). The application manages the window's lifetime; do not delete it.

---

## Setting the central widget

```cpp
auto* myWidget = new MyMainWidget(mainWindow.get());
mainWindow->setCentralWidget(myWidget);
```

The central widget is the primary content area. It is `nullptr` by default, so calling `setCentralWidget` is required to show any content.

`MainWindowInterface::setCentralWidget()`, `centralWidget()` and `takeCentralWidget()` hide the `QMainWindow` functions of the same names and behave like them. Banners stay above a new central widget, and `centralWidget()` returns your widget, not the Banners' container. An application built from Plugins can leave the central widget to one of them, see [The central widget](../plugins/plugin-context.md#the-central-widget). With `ApplicationConfig::Feature::ToolWindows` on, they act on the central area of the Tool Windows docking layout instead of `QMainWindow`'s own central slot, so call them through `MainWindowInterface` (the type `app.mainWindow()` returns), not through a `QMainWindow` pointer. Tool Windows are an optional build component under the LGPL-2.1 Qt-Advanced-Docking-System; see [Installation](../getting-started/installation.md#tool-windows-component) for the component and the static-linking option, and [Tool Windows](tool-windows.md) for registering them.

---

## Pre-built menu bar

The main window's menu bar is populated during `Application` construction with:

| Menu | Items |
|---|---|
| **File** | Settings, *(separator)*, Quit |
| **View** | Full Screen; the menu is not created when `Feature::ViewFullscreenAction` is disabled |
| **Window** | Layouts, Active Tool Window, Tool Windows; only with [Tool Windows](tool-windows.md#the-window-menu) on |
| **Help** | Help Contents *(while [help is active](../help/index.md#turning-help-on))*, Show Log in *file manager* and Report Bug in aIDE *(both off by default)*, About aIDE, About Qt |

Which optional items appear is set with [ApplicationConfig](../fundamentals/application-config.md#available-features). You can extend any menu using the action registry. See [Action Registry](../core/action-registry.md) for details on inserting and separating actions.

---

## Accessing the menu bar

The menu bar is the standard Qt `QMenuBar*`:

```cpp
mainWindow->menuBar()->addMenu(myCustomMenu);
```

---

## Keeping the window open

To ask the user about unsaved work before the main window closes, register a [Close Check](../fundamentals/application-lifecycle.md#close-checks).

---

## Window geometry persistence

aIDE automatically saves and restores the main window's size, position, and state (docked widgets, toolbars) to the unversionable settings store. It saves them shortly after the window is moved, resized or maximized, and when it closes, so a crash doesn't lose them. This happens transparently — no code is required. With Tool Windows on, their arrangement is saved and restored alongside; see [Tool Windows](tool-windows.md#saving-the-arrangement).
