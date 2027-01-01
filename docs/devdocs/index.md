# aIDE Developer Guide

**aIDE** is a C++20/Qt framework library for building Qt-based desktop applications. It eliminates the boilerplate of a Qt desktop application — giving you a pre-wired action registry, settings dialog, configurable keybindings, themes, notifications, and structured logging out of the box, so you can focus on your application's unique functionality.

Think of it as the [IntelliJ Platform](https://www.jetbrains.com/opensource/idea/), but for C++20 and Qt.

---

## What aIDE provides

| Feature | Description |
|---|---|
| **Action Registry** | Register `QAction`s under a `HierarchicalId` and look them up or bind them to menus anywhere in your application |
| **Settings Dialog** | A tree-structured settings UI; add your own pages with a single `app.settingsPageRegistry().addPage()` call |
| **Configurable Keybindings** | Per-action key sequences stored in `QSettings`, editable through the built-in keymap settings page |
| **Appearance** | Built-in System/Light/Dark themes, custom themes, Design Tokens and client style sheets, an Appearance settings page, and automatic OS dark/light mode following |
| **Notifications** | Balloons, a notification log, banners and "Got it" tooltips, with a settings page for per-group display and Do Not Disturb |
| **Tool Windows** | Optional build component: JetBrains-style dockable panels with bars, View Modes and saved layouts, plus built-in Notifications and Log Tool Windows |
| **End-User Help** | Help Contents, Context Help and a Settings dialog Help button that open your own web help |
| **Plugins** | Opt-in: separately built C++/Qt libraries that users enable and disable at run time, built against your Plugin SDK and using your Services; aIDE removes what they added when they stop (see [Plugins](plugins/index.md)) |
| **Structured Logging** | spdlog-based logging behind a `LoggerInterface`, keeping components decoupled from the logging backend |
| **Translation Support** | `TranslatorInterface` integrates Qt's `QTranslator` with a hook for loading additional translation files |
| **Qt Widgets** | Ready-made `AideTreeView`, `AideTableView`, `AideGroupBox`, `AideDialog`, `SearchFilterWidget`, and `SearchLineEdit` |

---

## Getting started

New to aIDE? Start here:

1. [Overview](getting-started/overview.md) — understand the architecture and key concepts
2. [Installation](getting-started/installation.md) — integrate aIDE into your CMake project
3. [Quick Start](getting-started/quick-start.md) — build your first aIDE application in minutes

Extending an application with Plugins, or writing one? See [Plugins](plugins/index.md).

---

## Requirements

| Dependency | Minimum version |
|---|---|
| CMake | 3.26 |
| C++ compiler | C++20 with `<format>` (e.g. GCC 13+, Clang 17+, Visual Studio 2022) |
| Qt | 6.5+ |
| Conan | 2.x *(recommended)* |

**Platforms:** Linux, macOS, Windows.
