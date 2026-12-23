# Overview

aIDE is a C++20/Qt framework library that provides the structural scaffolding every Qt desktop application needs — menus, settings, keybindings, themes, notifications, help, logging — so that you can build on top of a consistent, extensible foundation rather than reinventing it.

The design is inspired by the [IntelliJ Platform](https://plugins.jetbrains.com/docs/intellij/welcome.html): your application is a thin layer on top of a pre-wired platform that handles the infrastructure.

---

## Architecture

```
Application  (your entry point; derives from QApplication, takes an ApplicationConfig)
    └── ApplicationBuilder  (internal; creates, wires and owns all platform services)
         ├── core/
         │    ├── ActionRegistry      registers and looks up QActions by HierarchicalId
         │    ├── Settings            QSettings wrapper behind SettingsInterface
         │    ├── SettingsPageRegistry  the pages shown in the settings dialog
         │    ├── AppearanceManager   Themes, Design Tokens, style sheet, icons
         │    ├── NotificationManager groups, routing and the notification log
         │    └── ToolWindowManager   registers and places Tool Windows
         ├── gui/
         │    ├── MainWindow          the top-level QMainWindow with pre-built menus
         │    ├── SettingsDialog      tree-structured settings dialog
         │    ├── toolwindows/        docking layout (optional build component)
         │    └── widgets/            AideTreeView, AideTableView, SearchFilterWidget, …
         └── logger/                  spdlog-based, implements LoggerInterface
```

`aide::Application` is the single entry point. Constructing it wires everything together. You then compose your application on top by:

- Setting the central widget on the main window
- Adding settings pages to `app.settingsPageRegistry()`
- Registering actions with the action registry
- Extending existing menus
- Registering Themes, Notification groups, Tool Windows and Help Topics as you need them

---

## Key abstractions

| Abstraction | Header | Purpose |
|---|---|---|
| `aide::Application` | `aide/application.hpp` | Derives from `QApplication`; owns all platform services |
| `aide::ApplicationConfig` | `aide/applicationconfig.hpp` | Feature toggles, help setup and appearance registrations, passed to `Application` |
| `aide::core::MainWindowInterface` | `aide/mainwindowinterface.hpp` | The main window: central widget, Banners, notification log view |
| `aide::HierarchicalId` | `aide/hierarchicalid.hpp` | Multi-level ID used to address actions, menus, and settings keys |
| `aide::ActionRegistryInterface` | `aide/actionregistryinterface.hpp` | Register and look up `QAction`s; create and extend menus |
| `aide::SettingsInterface` | `aide/settingsinterface.hpp` | `QSettings` wrapper; get/set values by `HierarchicalId` |
| `aide::AideSettingsProvider` | `aide/aidesettingsprovider.hpp` | Provides the two shared settings stores (versionable and unversionable) |
| `aide::core::SettingsPage` | `aide/settings/settingspage.hpp` | Base class for custom settings pages |
| `aide::core::SettingsPageRegistry` | `aide/settings/settingspageregistry.hpp` | The application's settings pages; call `addPage()` on `app.settingsPageRegistry()` |
| `aide::AppearanceManager` | `aide/appearancemanager.hpp` | Themes, Design Tokens and client style sheets |
| `aide::NotificationManagerInterface` | `aide/notificationmanagerinterface.hpp` | Register notification groups, post notifications |
| `aide::ToolWindowManagerInterface` | `aide/toolwindowmanagerinterface.hpp` | Register, show and move Tool Windows |
| `aide::CloseCheckRegistryInterface` | `aide/closecheckregistryinterface.hpp` | Register Close Checks that can keep the application open |
| `aide::HelpTopicId` | `aide/helptopicid.hpp` | Names a page of your web help |
| `aide::LoggerInterface` | `aide/loggerinterface.hpp` | Logging abstraction backed by spdlog |
| `aide::gui::TranslatorInterface` | `aide/gui/translatorinterface.hpp` | Register additional Qt translation files |

---

## Pre-built menus and actions

aIDE creates `File`, `View` and `Help` menus automatically, and a `Window` menu when Tool Windows are on. The following actions are registered and available via `CONSTANTS()` (from `aide/aideconstants.hpp`):

| Constant | Menu location | Default behaviour | Present |
|---|---|---|---|
| `CONSTANTS().FILE_SETTINGS` | File → Settings | Opens the settings dialog | always |
| `CONSTANTS().FILE_QUIT` | File → Quit | Closes the application | always |
| `CONSTANTS().VIEW_FULLSCREEN` | View → Full Screen | Toggles full screen (F11) | unless `Feature::ViewFullscreenAction` is disabled (then there is no View menu) |
| `CONSTANTS().HELP_CONTENTS` | Help → Help Contents | Opens your web help | when [help is active](../help/index.md#turning-help-on) |
| `CONSTANTS().HELP_CONTEXT_HELP` | not in a menu | Opens help for the focused widget (F1) | when help is active |
| `CONSTANTS().HELP_SHOW_LOG_IN_FILE_MANAGER` | Help → Show Log in … | Opens the log file's folder | with `Feature::ShowLogInFileManagerAction` |
| `CONSTANTS().HELP_REPORT_BUG` | Help → Report Bug in aIDE | Opens a new aIDE issue in the browser | with `Feature::ReportBugAction` |
| `CONSTANTS().HELP_ABOUT_AIDE` | Help → About aIDE | Opens the About aIDE dialog | always |
| `CONSTANTS().HELP_ABOUT_QT` | Help → About Qt | Opens the Qt About dialog | always |

The Window menu's actions are listed in [Tool Windows](../ui/tool-windows.md#the-window-menu), the features in [ApplicationConfig](../fundamentals/application-config.md#available-features).

You can insert your own actions before or after these using [`ActionRegistryInterface`](../core/action-registry.md).
