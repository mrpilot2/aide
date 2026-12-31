#ifndef AIDE_PLUGIN_LIST_MODEL_HPP
#define AIDE_PLUGIN_LIST_MODEL_HPP

#include <functional>
#include <optional>
#include <vector>

#include <QAbstractItemModel>
#include <QString>
#include <QStringList>

#include <aide/aidecore_export.h>
#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>

#include "settings/plugins/pluginchoices.hpp"

namespace aide::core
{
    /**
     * @brief The rows of the Plugins settings page: sections, each with its
     * Plugins.
     *
     * "Needs attention" comes first, with every Plugin that can't run for a
     * reason other than being disabled. The Plugin Groups follow,
     * alphabetically by their display names, and "Other" with the Plugins
     * without a group comes last. Plugins are sorted by name within a
     * section. Empty sections are left out.
     *
     * A Plugin's check box shows its Enabled Choice, or the pending one the
     * user made and hasn't applied. Clicking it changes nothing by itself:
     * the model asks with enabledChoiceRequested(), and whoever decides
     * calls setPendingChoice().
     */
    class AIDECORE_EXPORT PluginListModel : public QAbstractItemModel
    {
        Q_OBJECT

    public:
        enum Role : int
        {
            VersionRole = Qt::UserRole + 1,
            VendorRole,
            /// pluginStatusText()
            StatusRole,
            /// PluginStatusTone
            ToneRole,
            /// pluginTags()
            TagsRole,
        };

        /// The translated name of a Plugin Group.
        using GroupDisplayName = std::function<QString(const QString& group)>;

        explicit PluginListModel(GroupDisplayName groupDisplayName,
                                 QObject* parent = nullptr);

        /// Keeps the pending choices that still differ from the Plugins'
        /// Enabled Choices.
        void setPlugins(std::vector<PluginRecord> plugins);

        /// A choice the user made and hasn't applied; one equal to the
        /// Plugin's Enabled Choice is dropped.
        void setPendingChoice(const PluginId& id, bool enabled);

        [[nodiscard]] const PendingChoices& pendingChoices() const;

        void clearPendingChoices();

        /// The pending choice for @p record, or else its Enabled Choice;
        /// true for a Required Plugin.
        [[nodiscard]] bool isEnabled(const PluginRecord& record) const;

        /// Whether the user can change the Enabled Choice of @p record: not
        /// for Required Plugins and Plugins without a usable ID.
        [[nodiscard]] static bool isChoosable(const PluginRecord& record);

        [[nodiscard]] const std::vector<PluginRecord>& plugins() const;

        /// Shows only the Plugins whose name, Plugin ID, vendor, group,
        /// description or library file contains every word of @p pattern;
        /// an empty pattern shows all.
        void setFilter(const QString& pattern);

        /// The row of the Plugin with @p id; invalid if it isn't shown.
        [[nodiscard]] QModelIndex indexOf(const PluginId& id) const;

        /// The Plugin of a row; nothing for a section.
        [[nodiscard]] std::optional<PluginRecord> recordAt(
            const QModelIndex& index) const;

        /// The group shown for @p record, translated; "Other" if it has none.
        [[nodiscard]] QString groupTitle(const PluginRecord& record) const;

        /// For the settings dialog's search, which finds the page by the
        /// names of its Plugins, filtered or not.
        [[nodiscard]] bool matchesAnyName(const QStringList& words) const;
        [[nodiscard]] double namesScore(const QStringList& words) const;

        [[nodiscard]] QModelIndex index(
            int row, int column,
            const QModelIndex& parent = QModelIndex()) const override;
        [[nodiscard]] QModelIndex parent(
            const QModelIndex& child) const override;
        [[nodiscard]] int rowCount(
            const QModelIndex& parent = QModelIndex()) const override;
        [[nodiscard]] int columnCount(
            const QModelIndex& parent = QModelIndex()) const override;
        [[nodiscard]] QVariant data(const QModelIndex& index,
                                    int role) const override;
        [[nodiscard]] Qt::ItemFlags flags(
            const QModelIndex& index) const override;
        /// For Qt::CheckStateRole, emits enabledChoiceRequested() and
        /// changes nothing.
        bool setData(const QModelIndex& index, const QVariant& value,
                     int role) override;

    signals:
        /// The user clicked the check box of the Plugin @p id.
        void enabledChoiceRequested(const aide::PluginId& id, bool enabled);

    private:
        struct Section
        {
            QString title;
            /// Indices into m_plugins.
            std::vector<std::size_t> plugins;
        };

        void rebuildSections();
        [[nodiscard]] bool passesFilter(const PluginRecord& record) const;
        [[nodiscard]] const PluginRecord* pluginAt(
            const QModelIndex& index) const;
        [[nodiscard]] QStringList names() const;

        GroupDisplayName m_groupDisplayName;
        std::vector<PluginRecord> m_plugins;
        QStringList m_filterWords;
        std::vector<Section> m_sections;
        PendingChoices m_pending;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_LIST_MODEL_HPP
