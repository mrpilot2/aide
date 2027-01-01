# Logging

aIDE provides a structured, spdlog-backed logging system behind a `LoggerInterface`. Components receive a `LoggerPtr` via injection, keeping them decoupled from the logging backend.

**Headers:**  
- `aide/loggerinterface.hpp` — the interface  
- `aide/logger/loggerfactory.hpp` — for creating named loggers outside of `Application`  
- `aide/logger/log_helper_macros.hpp` — macro-based logging (avoids `shared_ptr` overhead in hot paths)

---

## Accessing the default logger

The default logger is always available via `aide::Application::logger()` (`aide::CoreApplication::logger()` in a command-line tool):

```cpp
auto log = aide::Application::logger();
log->info("Application started");
log->debug("Loading config from {}", configPath);
```

---

## Named loggers

Named loggers write to the same log file as the default logger. Every line carries the logger's name, so you can filter the output by module:

```cpp
auto log = aide::Application::logger("my_module");
log->info("Module initialised");
```

Multiple calls with the same name return the same logger instance.

To create a named logger outside of an `Application` (e.g. in a library component):

```cpp
#include <aide/logger/loggerfactory.hpp>

auto log = aide::core::LoggerFactory::createLogger("my_module");
```

This also returns the same logger for the same name, and can be called on any thread.

---

## Log levels

```cpp
log->trace("Very detailed, high-frequency trace: value={}", x);
log->debug("Debug information useful during development");
log->info("Normal operational message");
log->warn("Something unexpected but recoverable: {}", detail);
log->error("An error occurred: {}", errorMessage);
log->critical("Unrecoverable failure: {}", fatalDetail);
```

All methods accept `std::format`-style format strings.

### Setting the log level

```cpp
log->setLevel(aide::LogLevel::Warn);  // suppress Trace, Debug, Info
```

`LogLevel` values: `Trace`, `Debug`, `Info`, `Warn`, `Error`, `Critical`, `Off`.

---

## Disabling console output

Log messages always go to the log file. Debug builds of aIDE also log to the console; builds with `NDEBUG` defined don't. To suppress the console sink in debug builds:

```cpp
aide::Application::disableLoggingToConsole();
```

Call this **before** constructing `aide::Application`.

`aide::CoreApplication`, for command-line tools, is the other way round: it doesn't log to the console until you call `aide::CoreApplication::enableLoggingToConsole()`, which applies to the loggers created after it. Code without either application class, such as a library component, uses `aide::core::LoggerFactory::enableLoggingToConsole()` and `disableLoggingToConsole()`, which both classes forward to. See [Command-line tools](../fundamentals/application-lifecycle.md#command-line-tools-aidecoreapplication).

---

## Macro-based logging

For hot paths where constructing a `shared_ptr<LoggerInterface>` per call is undesirable, use the logging macros from `aide/logger/log_helper_macros.hpp`. They call into spdlog directly:

```cpp
#include <aide/logger/log_helper_macros.hpp>

// Default logger
AIDE_LOG_TRACE("trace message: {}", value);
AIDE_LOG_DEBUG("debug: {}", value);
AIDE_LOG_INFO("info: {}", value);
AIDE_LOG_WARN("warn: {}", value);
AIDE_LOG_ERROR("error: {}", value);
AIDE_LOG_CRITICAL("critical: {}", value);

// Named logger
AIDE_CUSTOM_LOG_INFO("my_module", "info from module: {}", value);
AIDE_CUSTOM_LOG_ERROR("my_module", "error in module: {}", value);
```

If the named logger does not exist, the macros fall back to the default logger and emit a warning about the missing name.

---

## Injecting the logger into components

The recommended pattern is to accept a `LoggerPtr` in the constructor, allowing test doubles and different loggers per component:

```cpp
#include <aide/loggerinterface.hpp>

class MyComponent
{
public:
    explicit MyComponent(aide::LoggerPtr logger)
        : m_log(std::move(logger))
    {}

    void doWork()
    {
        m_log->info("Starting work");
        // ...
    }

private:
    aide::LoggerPtr m_log;
};

// At the call site:
MyComponent comp(aide::Application::logger("my_component"));
```

---

## Showing log records in Qt widgets

`aide::QtLogSink` (`aide/logger/qtlogsink.hpp`) is a thread-safe spdlog sink that makes log records available to Qt code. Each record is a `LogRecord` with `level` (a `LogLevel`), `timestamp`, `loggerName`, `message` (the unformatted text, without the file log's pattern) and `sequence`, which increases by one with every record the sink receives.

The sink keeps the last `QtLogSink::Capacity` (10,000) records in a ring buffer and drops the oldest first. `records()` returns a snapshot of the buffer, oldest first. Every new record is also delivered through the `recordLogged(aide::LogRecord)` signal. The signal is always queued and emitted on the thread the sink lives in, normally the GUI thread, whichever thread logged the record. A record is in `records()` as soon as it is logged, but its signal arrives only when the GUI thread's event loop runs.

### aIDE's own sink

aIDE attaches one process-wide sink to every logger `LoggerFactory` creates: the application logger, the loggers from `Application::logger(name)` and `LoggerFactory::createLogger(name)`, and their macro counterparts. It is attached when the logger is created, so it holds records from startup on. Read the buffered history first, then follow new records:

```cpp
#include <aide/logger/loggerfactory.hpp>
#include <aide/logger/qtlogsink.hpp>

auto& sink = aide::core::LoggerFactory::logSink();

QObject::connect(&sink, &aide::QtLogSink::recordLogged,
                 myLogView, &MyLogView::append);

for (const auto& record : sink.records()) { myLogView->append(record); }
```

Because the signal is queued, a record can be in the `records()` snapshot while its signal is still on the way. Have `append()` skip any record whose `sequence` is not greater than the last one it showed, so such a record is shown once.

For a ready-made view of these records, enable the built-in Log Tool Window with `app.enableLogToolWindow()`; see [Tool Windows](../ui/tool-windows.md#log).

### Your own sink

To capture a logger that aIDE doesn't create, attach a sink of your own. `spdlogSink()` can be attached to any number of spdlog loggers, and outlives the `QtLogSink` safely: once the `QtLogSink` is destroyed, records are no longer delivered.

```cpp
auto* sink = new aide::QtLogSink(myWidget);
auto logger = std::make_shared<spdlog::logger>("my_backend", sink->spdlogSink());
```

---

## Log file location

The log file is written to the platform's cache directory (`QStandardPaths::CacheLocation`):

| Platform | Path |
|---|---|
| Linux | `~/.cache/<OrgName>/<AppName>/` |
| macOS | `~/Library/Caches/<OrgName>/<AppName>/` |
| Windows | `%LOCALAPPDATA%\<OrgName>\<AppName>\cache\` |

If that directory can't be created, aIDE falls back to the temp directory. The file name is `<AppName>.log`, and it is rotated by size. `aide::core::LoggerFactory::logFilePath()` returns the resolved path, and `Feature::ShowLogInFileManagerAction` adds a Help menu action that opens it in the file manager.
