#include "pluginssettingspage.hpp"

#include <utility>

#include <QHBoxLayout>
#include <QItemSelectionModel>
#include <QPalette>
#include <QScrollBar>
#include <QSplitter>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>

#include <aide/aideconstants.hpp>
#include <aide/appearancemanager.hpp>
#include <aide/gui/widgets/aidetreeview.hpp>
#include <aide/gui/widgets/searchlineedit.hpp>
#include <aide/pluginlistinterface.hpp>

#include "appearance/designtokens.hpp"
#include "settings/plugins/plugindetails.hpp"
#include "settings/plugins/pluginrowdelegate.hpp"
#include "settings/searchpattern.hpp"

using aide::PluginId;
using aide::constants::CONSTANTS;
using aide::core::PluginDetails;
using aide::core::PluginListModel;
using aide::core::PluginStatusTone;
using aide::gui::PluginRowDelegate;
using aide::gui::PluginsSettingsPage;
using aide::widgets::AideTreeView;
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
} // namespace

PluginsSettingsPage::PluginsSettingsPage(
    const PluginListInterface& plugins,
    core::PluginListModel::GroupDisplayName groupName,
    UrlLauncherPtr urlLauncher, const AppearanceManager* appearance,
    QWidget* parent)
    : QWidget(parent)
    , core::SettingsPage(CONSTANTS().SETTINGS_PLUGINS)
    , m_plugins(plugins)
    , m_urlLauncher(std::move(urlLauncher))
    , m_appearance(appearance)
    , m_model(new PluginListModel(std::move(groupName), this))
    , m_search(new SearchLineEdit(this))
    , m_tree(new AideTreeView(this))
    , m_details(new QTextBrowser(this))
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

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(list);
    splitter->addWidget(m_details);
    splitter->setStretchFactor(0, listStretch);
    splitter->setStretchFactor(1, detailsStretch);

    auto* layout = new QHBoxLayout(this);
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

bool PluginsSettingsPage::isModified() const
{
    return false;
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
    reload();
}

void PluginsSettingsPage::apply() {}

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
    if (!record) {
        m_details->setHtml(
            coloured(tr("Select a plugin to see its details."),
                     palette().color(QPalette::PlaceholderText)));
        return;
    }
    m_details->setHtml(detailsHtml(core::pluginDetails(
        *record, m_model->plugins(), m_model->groupTitle(*record))));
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
