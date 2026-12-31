#include <array>
#include <memory>
#include <optional>
#include <vector>

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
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
    // Before the QApplication exists: tests run without a display.
    void prepareProcess()
    {
        if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM")) {
            qputenv("QT_QPA_PLATFORM", "offscreen");
        }
        // The Application refuses to start without one.
        if (QCoreApplication::organizationName().isEmpty()) {
            QCoreApplication::setOrganizationName(
                QStringLiteral("aide_plugin_test_host"));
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
        prepareProcess();
        const QDir location{m_location.path()};
        for (const auto& folder : pluginFolders) {
            copyPluginFolder(folder, location);
        }
        config.setEnabled(ApplicationConfig::Feature::Plugins, true)
            .setPluginLocationsFromEnvironment(false)
            .addPluginLocation(m_location.path())
            .setPluginSdk(sdk);
        m_application =
            std::make_unique<Application>(m_argc, m_argv.data(), config);
    }

    [[nodiscard]] Application& application() const { return *m_application; }

    [[nodiscard]] QString installLocation() const { return m_location.path(); }

private:
    // Deleted last, after the Application stopped the Plugins.
    QTemporaryDir m_location;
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
