#include <array>
#include <memory>
#include <optional>
#include <vector>

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QtGlobal>

#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/pluginlistinterface.hpp>
#include <aide/plugintesthost.hpp>
#include <aide/servicepublisherinterface.hpp>

using aide::Application;
using aide::ApplicationConfig;
using aide::HelpTopicId;
using aide::PluginId;
using aide::PluginRecord;
using aide::PluginSdkInfo;
using aide::PluginState;
using aide::PluginTestHost;
using aide::ServicePublisherInterface;

namespace
{
    // Before the QApplication exists: tests run without a display, and keep
    // their settings in @p settingsFolder.
    void prepareProcess(const QString& settingsFolder)
    {
        if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM")) {
            qputenv("QT_QPA_PLATFORM", "offscreen");
        }
        // The Application refuses to start without one.
        if (QCoreApplication::organizationName().isEmpty()) {
            QCoreApplication::setOrganizationName(
                QStringLiteral("aide_plugin_test_host"));
        }
        // setPath() doesn't move NativeFormat on macOS and Windows, which
        // isn't a file there.
        QSettings::setDefaultFormat(QSettings::IniFormat);
        for (const auto format :
             {QSettings::NativeFormat, QSettings::IniFormat}) {
            for (const auto scope :
                 {QSettings::UserScope, QSettings::SystemScope}) {
                QSettings::setPath(format, scope, settingsFolder);
            }
        }
    }

    // Copies the files of the plugin folder @p folder into a folder of the
    // same name in @p location.
    void copyPluginFolder(const QString& folder, const QDir& location)
    {
        const QFileInfo source{folder};
        if (!source.isDir()) {
            qWarning("Plugin Test Host: there is no plugin folder %s",
                     qUtf8Printable(folder));
            return;
        }
        const QString target = location.filePath(source.fileName());
        if (!QDir{}.mkpath(target)) {
            qWarning("Plugin Test Host: can't create %s",
                     qUtf8Printable(target));
            return;
        }
        const auto files = QDir{folder}.entryInfoList(QDir::Files);
        for (const auto& file : files) {
            const auto copy = target + QLatin1Char('/') + file.fileName();
            if (!QFile::copy(file.filePath(), copy)) {
                qWarning("Plugin Test Host: can't copy %s to %s",
                         qUtf8Printable(file.filePath()), qUtf8Printable(copy));
            }
        }
    }
} // namespace

class PluginTestHost::Impl
{
public:
    Impl(const QStringList& pluginFolders, const PluginSdkInfo& sdk,
         ApplicationConfig config)
    {
        const QDir folder{m_folder.path()};
        if (!m_folder.isValid() || !folder.mkpath(installLocation()) ||
            !folder.mkpath(settingsFolder())) {
            qWarning("Plugin Test Host: can't create a temporary folder: %s",
                     qUtf8Printable(m_folder.errorString()));
        } else {
            for (const auto& pluginFolder : pluginFolders) {
                copyPluginFolder(pluginFolder, QDir{installLocation()});
            }
        }
        prepareProcess(settingsFolder());
        config.setEnabled(ApplicationConfig::Feature::Plugins, true)
            .setPluginLocationsFromEnvironment(false)
            .addPluginLocation(installLocation())
            .setPluginSdk(sdk);
        m_application =
            std::make_unique<Application>(m_argc, m_argv.data(), config);
    }

    [[nodiscard]] Application& application() const { return *m_application; }

    [[nodiscard]] QString installLocation() const
    {
        return m_folder.filePath(QStringLiteral("plugins"));
    }

private:
    [[nodiscard]] QString settingsFolder() const
    {
        return m_folder.filePath(QStringLiteral("settings"));
    }

    // The Install Location and the settings. Deleted last, after the
    // Application stopped the Plugins, but not on Windows: the libraries of
    // the Plugins stay loaded until the process exits (ADR 0006), and a loaded
    // DLL can't be deleted.
    QTemporaryDir m_folder{QDir::tempPath() +
                           QStringLiteral("/aide_plugin_test_host-XXXXXX")};
    // The QApplication keeps referring to them.
    int m_argc{1};
    QByteArray m_name{"aide_plugin_test_host"};
    std::array<char*, 2> m_argv{m_name.data(), nullptr};
    std::unique_ptr<Application> m_application;
};

PluginTestHost::PluginTestHost(const QStringList& pluginFolders,
                               const PluginSdkInfo& sdk,
                               const ApplicationConfig& config)
    : m_impl{std::make_unique<Impl>(pluginFolders, sdk, config)}
{}

PluginTestHost::~PluginTestHost() = default;

ServicePublisherInterface& PluginTestHost::services() const
{
    return m_impl->application().services();
}

std::vector<PluginRecord> PluginTestHost::startPlugins()
{
    return m_impl->application().startPlugins();
}

std::vector<PluginRecord> PluginTestHost::plugins() const
{
    return m_impl->application().plugins().plugins();
}

std::optional<PluginRecord> PluginTestHost::plugin(const PluginId& id) const
{
    return m_impl->application().plugins().plugin(id);
}

std::optional<PluginState> PluginTestHost::pluginState(const PluginId& id) const
{
    const auto record = plugin(id);
    if (!record) { return std::nullopt; }
    return record->state;
}

std::vector<HelpTopicId> PluginTestHost::declaredHelpTopics(
    const PluginId& id) const
{
    return m_impl->application().declaredHelpTopics(id);
}

Application& PluginTestHost::application() const
{
    return m_impl->application();
}

QString PluginTestHost::installLocation() const
{
    return m_impl->installLocation();
}
