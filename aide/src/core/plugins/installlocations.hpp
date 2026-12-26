#ifndef AIDE_INSTALL_LOCATIONS_HPP
#define AIDE_INSTALL_LOCATIONS_HPP

#include <QString>
#include <QStringList>

namespace aide
{
    class LoggerInterface;
} // namespace aide

namespace aide::core
{
    /// Where the Install Locations come from.
    struct InstallLocationSources
    {
        /// The value of AIDE_PLUGIN_LOCATIONS: paths separated by
        /// QDir::listSeparator(). Empty if it is unset or turned off.
        QString environment;
        /// ApplicationConfig::pluginLocations().
        QStringList client;
        /// What relative paths are relative to.
        QString applicationFolder;
    };

    /// The absolute paths of the Install Locations that exist, each one once,
    /// those from the environment first.
    [[nodiscard]] QStringList findInstallLocations(
        const InstallLocationSources& sources, const LoggerInterface& logger);
} // namespace aide::core

#endif // AIDE_INSTALL_LOCATIONS_HPP
