#include "installlocations.hpp"

#include <QDir>

#include <aide/loggerinterface.hpp>

QStringList aide::core::findInstallLocations(
    const InstallLocationSources& sources, const LoggerInterface& logger)
{
    QStringList result;
    const auto add = [&](const QString& location) {
        if (location.isEmpty() || (sources.applicationFolder.isEmpty() &&
                                   QDir::isRelativePath(location))) {
            logger.warn(
                "Ignoring the Install Location \"{}\": it can't be resolved to "
                "a folder",
                location.toStdString());
            return;
        }
        const auto path = QDir::cleanPath(
            QDir{sources.applicationFolder}.absoluteFilePath(location));
        if (!QDir{path}.exists()) {
            logger.debug("Skipping the Install Location {}: no such folder",
                         path.toStdString());
            return;
        }
        if (!result.contains(path)) { result.append(path); }
    };

    const auto fromEnvironment =
        sources.environment.split(QDir::listSeparator(), Qt::SkipEmptyParts);
    for (const auto& location : fromEnvironment) {
        logger.info("Install Location from AIDE_PLUGIN_LOCATIONS: {}",
                    location.toStdString());
        add(location);
    }
    for (const auto& location : sources.client) {
        add(location);
    }
    return result;
}
