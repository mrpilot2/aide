# The plugin system requires a shared aIDE

aIDE is static by default, but its plugin system is only available when aIDE is built as shared libraries. A static aIDE linked into both the application and a plugin gives the process two aIDEs: loggers and settings are duplicated, and `qobject_cast` to aIDE classes fails silently. A shared aIDE gives one copy on every platform, at the price of clients shipping its libraries.

## Considered Options

- **Static aIDE exported from the executable**: keeps static clients possible, but every client would have to link all of aIDE into its executable and export it, and on Windows and macOS each plugin would be tied to that one executable.

## Consequences

- In a static build the plugin feature is unavailable: enabling it logs a warning and the application runs without plugins. Clients that don't use plugins can stay static.
- Public classes need export macros, because `CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS` doesn't export data such as `staticMetaObject`.
