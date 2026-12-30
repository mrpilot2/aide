#include "pluginssettingspage.hpp"

#include <utility>

#include <QCheckBox>
#include <QCoreApplication>
#include <QItemSelectionModel>
#include <QMessageBox>
#include <QPalette>
#include <QScrollBar>
#include <QSplitter>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>

#include <aide/aideconstants.hpp>
#include <aide/appearancemanager.hpp>
#include <aide/gui/widgets/aidetreeview.hpp>
#include <aide/gui/widgets/banner.hpp>
#include <aide/gui/widgets/searchlineedit.hpp>
#include <aide/notificationtype.hpp>
#include <aide/pluginlistinterface.hpp>

#include "appearance/designtokens.hpp"
#include "settings/plugins/plugindetails.hpp"
#include "settings/plugins/pluginrowdelegate.hpp"
#include "settings/searchpattern.hpp"

using aide::PluginId;
using aide::constants::CONSTANTS;
using aide::core::PluginChoiceCascade;
using aide::core::PluginDetails;
using aide::core::PluginListModel;
using aide::core::PluginStatusTone;
using aide::gui::PluginRowDelegate;
using aide::gui::PluginsPagePrompts;
using aide::gui::PluginsSettingsPage;
using aide::widgets::AideTreeView;
using aide::widgets::Banner;
using aide::widgets::SearchLineEdit;

namespace
{
    constexpr int listStretch{3};
    constexpr int detailsStretch{2};

    QString escaped(const QString& text)
    {
        return text.toHtmlEscaped();
    }

    QString coloured(const QString& text, const QColor& color)
    {
        if (!color.isValid()) { return escaped(text); }
        return QStringLiteral("<span style=\"color:%1\">%2</span>")
            .arg(color.name(), escaped(text));
    }

    // In the Data font of the design system, like every version and ID.
    QString dataText(const QString& text)
    {
        if (text.isEmpty()) { return {}; }
        return QStringLiteral("<span style=\"font-family:'%1'\">%2</span>")
            .arg(aide::design::dataFont(QFont{}).families().join(
                     QStringLiteral("','")),
                 escaped(text));
    }

    QString link(const QUrl& url, const QString& text)
    {
        return QStringLiteral("<a href=\"%1\">%2</a>")
            .arg(escaped(url.toString()), escaped(text));
    }

    // Asks the user with message boxes.
    class MessageBoxPrompts : public PluginsPagePrompts
    {
    public:
        explicit MessageBoxPrompts(QWidget* parent)
            : m_parent{parent}
        {}

        bool confirm(const QString& text) override
        {
            return QMessageBox::question(m_parent, title(), text,
                                         QMessageBox::Ok | QMessageBox::Cancel,
                                         QMessageBox::Ok) == QMessageBox::Ok;
        }

        void inform(const QString& text) override
        {
            QMessageBox::information(m_parent, title(), text);
        }

        void warn(const QString& text) override
        {
            QMessageBox::warning(m_parent, title(), text);
        }

    private:
        static QString title()
        {
            return QCoreApplication::translate("aide::gui::PluginsSettingsPage",
                                               "Plugins");
        }

        QPointer<QWidget> m_parent;
    };
} // namespace

PluginsSettingsPage::PluginsSettingsPage(
    const PluginListInterface& plugins, core::PluginChoiceApplier& applier,
    core::PluginListModel::GroupDisplayName groupName,
    UrlLauncherPtr urlLauncher, const AppearanceManager* appearance,
    QWidget* parent)
    : QWidget(parent)
    , core::SettingsPage(CONSTANTS().SETTINGS_PLUGINS)
    , m_plugins(plugins)
    , m_applier(applier)
    , m_urlLauncher(std::move(urlLauncher))
    , m_prompts(std::make_unique<MessageBoxPrompts>(this))
    , m_appearance(appearance)
    , m_model(new PluginListModel(std::move(groupName), this))
    , m_search(new SearchLineEdit(this))
    , m_tree(new AideTreeView(this))
    , m_details(new QTextBrowser(this))
    , m_enabled(new QCheckBox(tr("Enabled"), this))
    , m_banners(new QVBoxLayout)
{
    m_search->setPlaceholderText(
        tr("Search by name, ID, vendor, group, description or file"));
    m_search->setClearButtonEnabled(true);

    m_tree->setModel(m_model);
    m_tree->setItemDelegate(new PluginRowDelegate(
        [this](PluginStatusTone tone) { return toneColor(tone); }, m_tree));
    m_tree->setHeaderHidden(true);
    m_tree->setRootIsDecorated(false);
    m_tree->setItemsExpandable(false);
    m_tree->setIndentation(0);
    m_tree->setPlaceHolderText(tr("No plugins"));

    m_details->setOpenLinks(false);
    m_details->setOpenExternalLinks(false);

    auto* list       = new QWidget(this);
    auto* listLayout = new QVBoxLayout(list);
    listLayout->setContentsMargins(0, 0, 0, 0);
    listLayout->addWidget(m_search);
    listLayout->addWidget(m_tree);

    auto* detailPane   = new QWidget(this);
    auto* detailLayout = new QVBoxLayout(detailPane);
    detailLayout->setContentsMargins(0, 0, 0, 0);
    detailLayout->addWidget(m_enabled);
    detailLayout->addWidget(m_details);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(list);
    splitter->addWidget(detailPane);
    splitter->setStretchFactor(0, listStretch);
    splitter->setStretchFactor(1, detailsStretch);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(m_banners);
    layout->addWidget(splitter);

    connect(m_search, &SearchLineEdit::textChanged, this,
            &PluginsSettingsPage::filter);
    connect(m_tree->selectionModel(), &QItemSelectionModel::currentChanged,
            this, &PluginsSettingsPage::showDetails);
    connect(m_details, &QTextBrowser::anchorClicked, this,
            [this](const QUrl& url) {
                if (m_urlLauncher != nullptr) {
                    static_cast<void>(
                        m_urlLauncher->openUrl(url.toString().toStdString()));
                }
            });
    connect(&m_plugins, &PluginListInterface::pluginStateChanged, this,
            &PluginsSettingsPage::reload);
    connect(m_model, &PluginListModel::enabledChoiceRequested, this,
            &PluginsSettingsPage::requestChoice);
    connect(m_enabled, &QCheckBox::clicked, this,
            [this](bool checked) { requestChoice(selectedPlugin(), checked); });
    if (m_appearance != nullptr) {
        connect(m_appearance, &AppearanceManager::appearanceChanged, this,
                [this] {
                    m_tree->viewport()->update();
                    showDetails();
                });
    }

    reload();
}

QWidget* PluginsSettingsPage::widget()
{
    return this;
}

void PluginsSettingsPage::setRestartFunction(std::function<void()> restart)
{
    m_restart = std::move(restart);
    updateBanners();
}

void PluginsSettingsPage::setStartedWithoutPlugins(bool startedWithoutPlugins)
{
    delete m_withoutPluginsBanner;
    if (!startedWithoutPlugins) { return; }
    m_withoutPluginsBanner = new Banner(
        NotificationType::Information,
        tr("The application started without plugins: no plugin runs, and "
           "changes take effect after a restart."),
        this);
    m_withoutPluginsBanner->setObjectName(
        QStringLiteral("aide_startedWithoutPlugins"));
    m_withoutPluginsBanner->setClosable(false);
    m_banners->insertWidget(0, m_withoutPluginsBanner);
}

void PluginsSettingsPage::setPrompts(
    std::unique_ptr<PluginsPagePrompts> prompts)
{
    m_prompts = std::move(prompts);
}

bool PluginsSettingsPage::isModified() const
{
    return !m_model->pendingChoices().empty();
}

QStringList PluginsSettingsPage::groupTitles() const
{
    return {tr("Plugins")};
}

aide::HelpTopicId PluginsSettingsPage::helpTopicId() const
{
    return HelpTopicId{QStringLiteral("plugins")};
}

void PluginsSettingsPage::reset()
{
    m_model->clearPendingChoices();
    reload();
}

void PluginsSettingsPage::apply()
{
    const auto pending = m_model->pendingChoices();
    if (pending.empty()) { return; }
    // Before applying: the Plugins that start and stop reload the page.
    m_model->clearPendingChoices();
    const auto applied = m_applier.applyChoices(pending);
    reload();
    tellAbout(applied);
}

void PluginsSettingsPage::requestChoice(const PluginId& id, bool enabled)
{
    if (id.isEmpty()) { return; }
    const auto& all = m_model->plugins();
    if (enabled) {
        const auto cascade =
            core::enablingCascade(id, all, m_model->pendingChoices());
        if (confirmEnabling(cascade)) {
            for (const auto& changed : cascade.changed) {
                m_model->setPendingChoice(changed, true);
            }
        }
    } else if (confirmDisabling(id, core::disablingCascade(id, all))) {
        m_model->setPendingChoice(id, false);
    }
    updateBanners();
    showDetails();
}

bool PluginsSettingsPage::confirmDisabling(const PluginId& id,
                                           const PluginChoiceCascade& cascade)
{
    if (cascade.stopped.empty()) { return true; }
    return m_prompts->confirm(tr("Disabling %1 also stops %2.")
                                  .arg(core::pluginName(id, m_model->plugins()),
                                       namesOf(cascade.stopped)));
}

bool PluginsSettingsPage::confirmEnabling(const PluginChoiceCascade& cascade)
{
    QStringList parts;
    if (cascade.changed.size() > 1) {
        parts << tr("Also enable %1?")
                     .arg(namesOf({std::next(cascade.changed.begin()),
                                   cascade.changed.end()}));
    }
    if (!cascade.cannotRun.empty()) {
        parts << tr("These can't run: %1").arg(namesOf(cascade.cannotRun));
    }
    if (parts.isEmpty()) { return true; }
    return m_prompts->confirm(parts.join(QStringLiteral("\n\n")));
}

QString PluginsSettingsPage::namesOf(const std::vector<PluginId>& ids) const
{
    QStringList names;
    for (const auto& id : ids) {
        names << core::pluginName(id, m_model->plugins());
    }
    return names.join(QStringLiteral(", "));
}

void PluginsSettingsPage::tellAbout(const core::AppliedChoices& applied)
{
    if (!applied.restartReasons.isEmpty()) {
        m_prompts->inform(
            tr("The changes take effect after a restart of the application:") +
            QStringLiteral("\n") +
            applied.restartReasons.join(QStringLiteral("\n")));
    }
    for (const auto& failure : applied.startFailures) {
        m_prompts->warn(tr("%1 failed to start: %2")
                            .arg(failure.displayName(), failure.reason));
    }
}

void PluginsSettingsPage::updateBanners()
{
    delete m_pendingBanner;
    delete m_restartBanner;

    const auto pending = m_model->pendingChoices().size();
    if (pending > 0) {
        m_pendingBanner =
            new Banner(NotificationType::Information,
                       tr("Changes not applied: %1").arg(pending), this);
        m_pendingBanner->setClosable(false);
        m_banners->addWidget(m_pendingBanner);
    }

    QStringList names;
    for (const auto& record : m_model->plugins()) {
        if (record.restartRequired) { names << record.displayName(); }
    }
    if (!names.isEmpty()) {
        m_restartBanner =
            new Banner(NotificationType::Warning,
                       tr("Restart the application to apply the changes to: %1")
                           .arg(names.join(QStringLiteral(", "))),
                       this);
        m_restartBanner->setClosable(false);
        if (m_restart) {
            m_restartBanner->addAction(
                {.title = tr("Restart Now"), .handler = m_restart});
        }
        m_banners->addWidget(m_restartBanner);
    }
}

void PluginsSettingsPage::updateEnabledBox(
    const std::optional<PluginRecord>& record)
{
    m_enabled->setVisible(record.has_value());
    if (!record) { return; }
    m_enabled->setChecked(m_model->isEnabled(*record));
    m_enabled->setEnabled(PluginListModel::isChoosable(*record));
    m_enabled->setToolTip(core::pluginTags(*record, m_model->plugins())
                              .join(QStringLiteral(", ")));
}

bool PluginsSettingsPage::matches(const QString& pattern)
{
    if (SettingsPage::matches(pattern)) { return true; }
    return m_model->matchesAnyName(core::tokenizeSearchPattern(pattern));
}

double PluginsSettingsPage::score(const QStringList& words)
{
    return SettingsPage::score(words) + m_model->namesScore(words);
}

void PluginsSettingsPage::reload()
{
    const auto selected       = selectedPlugin();
    const auto scrollPosition = m_tree->verticalScrollBar()->value();
    m_model->setPlugins(m_plugins.plugins());
    restoreView(selected, scrollPosition);
    updateBanners();
}

void PluginsSettingsPage::filter(const QString& pattern)
{
    const auto selected       = selectedPlugin();
    const auto scrollPosition = m_tree->verticalScrollBar()->value();
    m_model->setFilter(pattern);
    restoreView(selected, scrollPosition);
}

void PluginsSettingsPage::restoreView(const PluginId& id, int scrollPosition)
{
    m_tree->expandAll();
    m_tree->verticalScrollBar()->setValue(scrollPosition);
    auto index = m_model->indexOf(id);
    if (!index.isValid() && m_model->rowCount() > 0) {
        index = m_model->index(0, 0, m_model->index(0, 0));
    }
    m_tree->selectionModel()->setCurrentIndex(
        index, QItemSelectionModel::ClearAndSelect);
    showDetails();
}

void PluginsSettingsPage::showDetails()
{
    const auto record = m_model->recordAt(m_tree->currentIndex());
    updateEnabledBox(record);
    if (!record) {
        m_details->setHtml(
            coloured(tr("Select a plugin to see its details."),
                     palette().color(QPalette::PlaceholderText)));
        return;
    }
    auto details = core::pluginDetails(*record, m_model->plugins(),
                                       m_model->groupTitle(*record));
    if (m_model->pendingChoices().contains(record->descriptor.id())) {
        details.tags << core::pluginChangedTag();
    }
    m_details->setHtml(detailsHtml(details));
}

PluginId PluginsSettingsPage::selectedPlugin() const
{
    const auto record = m_model->recordAt(m_tree->currentIndex());
    return record ? record->descriptor.id() : PluginId{};
}

QString PluginsSettingsPage::detailsHtml(const PluginDetails& details) const
{
    QString html   = QStringLiteral("<h3>%1</h3>").arg(escaped(details.name));
    QString status = coloured(details.status, toneColor(details.tone));
    for (const auto& tag : details.tags) {
        status += QStringLiteral(" &nbsp;[%1]").arg(escaped(tag));
    }
    html += QStringLiteral("<p>%1</p>").arg(status);
    if (!details.description.isEmpty()) {
        html += QStringLiteral("<p>%1</p>").arg(escaped(details.description));
    }

    const auto quiet = palette().color(QPalette::PlaceholderText);
    QString rows;
    const auto addRow = [&rows, &quiet](const QString& label,
                                        const QString& valueHtml) {
        if (valueHtml.isEmpty()) { return; }
        rows += QStringLiteral(
                    "<tr><td style=\"color:%1; padding-right:8px\">%2</td>"
                    "<td>%3</td></tr>")
                    .arg(quiet.name(), escaped(label), valueHtml);
    };

    addRow(tr("Version"), dataText(details.version));
    addRow(tr("Vendor"), escaped(details.vendor));
    addRow(tr("Group"), escaped(details.group));
    addRow(tr("Plugin ID"), dataText(details.pluginId));

    QStringList dependencies;
    for (const auto& dependency : details.dependencies) {
        QString text = escaped(dependency.name);
        if (!dependency.minimumVersion.isNull()) {
            text += QStringLiteral(" ≥ %1").arg(
                dataText(dependency.minimumVersion.toString()));
        }
        if (dependency.optional) {
            text += QLatin1Char(' ') + tr("(optional)");
        }
        text += QStringLiteral(" — ") +
                coloured(dependency.state, toneColor(dependency.tone));
        dependencies << text;
    }
    addRow(tr("Depends on"), dependencies.join(QStringLiteral("<br>")));
    addRow(tr("Used by"),
           escaped(details.dependents.join(QStringLiteral(", "))));

    QStringList links;
    if (details.projectUrl.isValid()) {
        links << link(details.projectUrl, tr("Project"));
    }
    if (details.docsUrl.isValid()) {
        links << link(details.docsUrl, tr("Documentation"));
    }
    addRow(tr("Links"), links.join(QStringLiteral(" · ")));
    addRow(tr("Copyright"), escaped(details.copyright));
    addRow(tr("License"), escaped(details.license));
    addRow(tr("Library"), dataText(details.libraryPath));

    QStringList problems;
    for (const auto& problem : details.problems) {
        problems << escaped(problem);
    }
    addRow(tr("Problems"), problems.join(QStringLiteral("<br>")));
    if (details.requiresRestart) {
        addRow(tr("Note"),
               escaped(tr("Enabling or disabling it takes effect after a "
                          "restart")));
    }

    return html + QStringLiteral("<table>%1</table>").arg(rows);
}

QColor PluginsSettingsPage::toneColor(PluginStatusTone tone) const
{
    const auto token = [tone]() -> QString {
        switch (tone) {
        case PluginStatusTone::Success:
            return QStringLiteral("severity-success");
        case PluginStatusTone::Warning:
            return QStringLiteral("severity-warning");
        case PluginStatusTone::Error:
            return QStringLiteral("severity-error");
        case PluginStatusTone::Neutral:
            break;
        }
        return {};
    }();
    if (token.isEmpty()) { return palette().color(QPalette::PlaceholderText); }
    if (m_appearance.isNull()) { return palette().color(QPalette::Text); }
    return m_appearance->color(token);
}
