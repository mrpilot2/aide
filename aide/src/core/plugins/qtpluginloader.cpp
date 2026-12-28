#include "qtpluginloader.hpp"

#include <QDir>
#include <QFileInfo>
#include <QPluginLoader>
#include <QStringList>

#ifdef Q_OS_WIN
#include <string>

#include <QScopeGuard>
#include <qt_windows.h>
#endif

#include <aide/pluginfactoryinterface.hpp>

using aide::PluginFactoryInterface;
using aide::core::InstallLocationContent;
using aide::core::PluginLoadResult;
using aide::core::QtPluginLoader;

namespace
{
    // Not QLibrary::isLibrary(): it takes a Plugin ID with a segment "so" for
    // the suffix of a versioned library.
    QStringList libraryNameFilters()
    {
#ifdef Q_OS_WIN
        return {QStringLiteral("*.dll")};
#elif defined(Q_OS_MACOS)
        return {QStringLiteral("*.dylib"), QStringLiteral("*.so"),
                QStringLiteral("*.bundle")};
#else
        return {QStringLiteral("*.so")};
#endif
    }

    // Lets the library find the libraries in its own folder. Elsewhere its run
    // path does that, see aide_install_plugin().
    bool loadLibrary(QPluginLoader& loader)
    {
#ifdef Q_OS_WIN
        // Qt loads without searching that folder. Load the library first, from
        // exactly the path Qt uses: Qt then gets the module already loaded.
        // Unlike SetDllDirectory(), the flags affect only this one call.
        const std::wstring path =
            QDir::toNativeSeparators(loader.fileName()).toStdWString();
        // As Qt does: no message boxes about broken libraries.
        DWORD errorMode{};
        SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX,
                           &errorMode);
        const HMODULE handle =
            LoadLibraryExW(path.c_str(), nullptr,
                           LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
                               LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        SetThreadErrorMode(errorMode, nullptr);
        // Qt holds the module itself once it has loaded it.
        const auto release = qScopeGuard([handle] {
            if (handle != nullptr) { FreeLibrary(handle); }
        });
#endif
        // Also after a failure, for the error text.
        return loader.load();
    }
} // namespace

InstallLocationContent QtPluginLoader::findLibraries(
    const QString& installLocation) const
{
    InstallLocationContent result;

    const QDir location{installLocation};
    const auto misplaced =
        location.entryInfoList(libraryNameFilters(), QDir::Files, QDir::Name);
    for (const auto& file : misplaced) {
        result.misplaced.append(file.absoluteFilePath());
    }

    const auto folders =
        location.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const auto& folder : folders) {
        const auto files = QDir{folder.absoluteFilePath()}.entryInfoList(
            libraryNameFilters(), QDir::Files, QDir::Name);
        const auto content = QDir{folder.absoluteFilePath()}.entryList(
            QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        for (const auto& file : files) {
            // metaData() reads the file without loading the library.
            const auto metaData =
                QPluginLoader{file.absoluteFilePath()}.metaData();
            if (metaData.value(QLatin1String{"IID"}).toString() !=
                QLatin1String{
                    qobject_interface_iid<PluginFactoryInterface*>()}) {
                continue;
            }
            auto neighbours = content;
            neighbours.removeOne(file.fileName());
            result.plugins.push_back(
                {.path = file.absoluteFilePath(),
                 .metadata =
                     metaData.value(QLatin1String{"MetaData"}).toObject(),
                 .neighbours = neighbours});
        }
    }
    return result;
}

PluginLoadResult QtPluginLoader::load(const QString& libraryPath)
{
    // Destroying the QPluginLoader doesn't unload the library.
    QPluginLoader loader{libraryPath};
    // A missing symbol is then an error here, not a crash at its first use.
    // Setting hints replaces Qt's default, so that one is named too.
    loader.setLoadHints(QLibrary::ResolveAllSymbolsHint |
                        QLibrary::PreventUnloadHint);
    const auto* factory =
        loadLibrary(loader)
            ? qobject_cast<PluginFactoryInterface*>(loader.instance())
            : nullptr;
    if (factory == nullptr) {
        return {.plugin = nullptr, .error = loader.errorString()};
    }
    return {.plugin = factory->create(), .error = {}};
}
