# API Reference

This section contains the full API reference generated from the aIDE source code using [Doxygen](https://www.doxygen.nl/) and [doxybook2](https://github.com/matusnovak/doxybook2).

!!! info "CI-generated content"
    The pages in this section are generated automatically during the CI build. If you are viewing the docs locally without running doxybook2, only this index page will be present.

    To generate the API reference locally:

    ```bash
    # 1. Generate Doxygen XML
    doxygen docs/devdocs/Doxyfile

    # 2. Convert to Markdown with doxybook2
    doxybook2 --input build/doxygen/xml \
              --output docs/devdocs/api-reference \
              --config .doxybook/config.json
    ```

---

## Browse

- [Classes](index_classes.md) — all classes and structs
- [Namespaces](index_namespaces.md) — all namespaces

---

## Namespaces

The entire aIDE public API lives under the `aide` namespace:

| Namespace | Description |
|---|---|
| `aide` | Core types: `Application`, `ApplicationConfig`, `HierarchicalId`, `ActionRegistryInterface`, `SettingsInterface`, `AppearanceManager`, `Theme`, `NotificationManagerInterface`, `ToolWindowManagerInterface`, `CloseCheckRegistryInterface`, `HelpTopicId` |
| `aide::core` | `MainWindowInterface`, `SettingsPage`, `SettingsPageRegistry`, `LoggerFactory` |
| `aide::gui` | `TranslatorInterface` |
| `aide::widgets` | `AideTreeView`, `AideTableView`, `AideGroupBox`, `AideDialog`, `SearchFilterWidget`, `SearchLineEdit`, `Banner`, `GotItTooltip`, `NotificationView` |
| `aide::constants` | `CONSTANTS()` — well-known `HierarchicalId` values |

---

## Public headers

All public headers are installed under the `aide/` prefix:

```
aide/actionregistryinterface.hpp
aide/aideconstants.hpp
aide/aidesettingsprovider.hpp
aide/appearancemanager.hpp
aide/appearanceregistrations.hpp
aide/application.hpp
aide/applicationconfig.hpp
aide/builtintoolwindows.hpp
aide/closecheckregistryinterface.hpp
aide/colorscheme.hpp
aide/githubrepository.hpp
aide/gui/translatorinterface.hpp
aide/gui/widgets/aidedialog.hpp
aide/gui/widgets/aidegroupbox.hpp
aide/gui/widgets/aidetableview.hpp
aide/gui/widgets/aidetreeview.hpp
aide/gui/widgets/banner.hpp
aide/gui/widgets/gotittooltip.hpp
aide/gui/widgets/notificationballoon.hpp
aide/gui/widgets/notificationview.hpp
aide/gui/widgets/searchfilterwidget.hpp
aide/gui/widgets/searchlineedit.hpp
aide/helptopicid.hpp
aide/hierarchicalid.hpp
aide/logger/log_helper_macros.hpp
aide/logger/loggerfactory.hpp
aide/logger/qtlogsink.hpp
aide/loggerinterface.hpp
aide/mainwindowinterface.hpp
aide/menucontainerinterface.hpp
aide/notification.hpp
aide/notificationaction.hpp
aide/notificationballoonplacement.hpp
aide/notificationdisplaytype.hpp
aide/notificationgroup.hpp
aide/notificationid.hpp
aide/notificationmanager.hpp
aide/notificationmanagerinterface.hpp
aide/notificationtype.hpp
aide/settings/settingspage.hpp
aide/settings/settingspageregistry.hpp
aide/settingsinterface.hpp
aide/theme.hpp
aide/themetokens.hpp
aide/toolwindowdescriptor.hpp
aide/toolwindowmanagerinterface.hpp
aide/urllauncherinterface.hpp
aide/utils/systemmemory.hpp
aide/widgethelptopic.hpp
```
