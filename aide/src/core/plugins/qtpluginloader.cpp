#include "qtpluginloader.hpp"

#include <QDir>
#include <QFileInfo>
#include <QPluginLoader>
#include <QStringList>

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
        for (const auto& file : files) {
            // metaData() reads the file without loading the library.
            const auto metaData =
                QPluginLoader{file.absoluteFilePath()}.metaData();
            if (metaData.value(QLatin1String{"IID"}).toString() !=
                QLatin1String{
                    qobject_interface_iid<PluginFactoryInterface*>()}) {
                continue;
            }
            result.plugins.push_back(
                {.path = file.absoluteFilePath(),
                 .metadata =
                     metaData.value(QLatin1String{"MetaData"}).toObject()});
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
        qobject_cast<PluginFactoryInterface*>(loader.instance());
    if (factory == nullptr) {
        return {.plugin = nullptr, .error = loader.errorString()};
    }
    return {.plugin = factory->create(), .error = {}};
}
