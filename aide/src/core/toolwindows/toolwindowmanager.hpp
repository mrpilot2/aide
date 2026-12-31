#ifndef AIDE_TOOL_WINDOW_MANAGER_HPP
#define AIDE_TOOL_WINDOW_MANAGER_HPP

#include <map>
#include <string>

#include <aide/actionregistryinterface.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "deferredsave.hpp"
#include "help/showhelpusecase.hpp"
#include "toolwindowarrangement.hpp"
#include "toolwindowlayouts.hpp"
#include "toolwindowmodel.hpp"
#include "toolwindowview.hpp"

class QAction;

namespace aide
{
    class SettingsInterface;
} // namespace aide

namespace aide::core
{
    /**
     * @brief The Tool Window Manager behind Application::toolWindowManager().
     *
     * Keeps the rules in a ToolWindowModel, the content factories and the
     * activate actions, and mirrors every change to a ToolWindowView. Without
     * a view (Tool Windows off) every registration is refused.
     *
     * The working arrangement is read from @p settings on construction and
     * written shortly after every change, on quit and when the manager is
     * destroyed. A Tool Window ID's stored state is
     * applied when that ID is registered, whenever that is, and states of
     * IDs not registered in a session are kept. The saved Tool Window Layouts
     * are read from and written to @p settings in the same way.
     */
    class ToolWindowManager
        : public ToolWindowManagerInterface
        , public ToolWindowViewListener
    {
        Q_OBJECT
    public:
        /// @p help opens Tool Window Help Topics; it must outlive the
        /// manager.
        ToolWindowManager(ActionRegistryInterfacePtr actionRegistry,
                          LoggerPtr logger, ToolWindowView* view,
                          SettingsInterface& settings,
                          const ShowHelpUseCase& help);
        ~ToolWindowManager() override;
        ToolWindowManager(const ToolWindowManager&)            = delete;
        ToolWindowManager& operator=(const ToolWindowManager&) = delete;
        ToolWindowManager(ToolWindowManager&&)                 = delete;
        ToolWindowManager& operator=(ToolWindowManager&&)      = delete;

        /// The ActionRegistry ID of the activate action of Tool Window @p id.
        static HierarchicalId activateActionId(const HierarchicalId& id);

        bool registerToolWindow(const ToolWindowDescriptor& descriptor,
                                ToolWindowFactory factory) override;
        bool registerToolWindow(const ToolWindowDescriptor& descriptor,
                                QWidget* content) override;
        bool unregisterToolWindow(const HierarchicalId& id) override;

        [[nodiscard]] bool isRegistered(
            const HierarchicalId& id) const override;
        [[nodiscard]] std::vector<HierarchicalId> toolWindows() const override;

        void activate(const HierarchicalId& id) override;
        void show(const HierarchicalId& id) override;
        void hide(const HierarchicalId& id) override;

        [[nodiscard]] bool isVisible(const HierarchicalId& id) const override;
        [[nodiscard]] std::optional<HierarchicalId> activeToolWindow()
            const override;
        [[nodiscard]] std::optional<ToolWindowAnchor> anchor(
            const HierarchicalId& id) const override;
        [[nodiscard]] std::optional<ToolWindowSplit> split(
            const HierarchicalId& id) const override;
        [[nodiscard]] bool isRemovedFromBar(
            const HierarchicalId& id) const override;

        [[nodiscard]] std::optional<ToolWindowViewMode> viewMode(
            const HierarchicalId& id) const override;
        void setViewMode(const HierarchicalId& id,
                         ToolWindowViewMode mode) override;

        void moveTo(const HierarchicalId& id, ToolWindowAnchor anchor,
                    ToolWindowSplit split) override;
        void moveTo(const HierarchicalId& id, ToolWindowPlace place) override;
        [[nodiscard]] std::optional<ToolWindowPlace> place(
            const HierarchicalId& id) const override;
        bool addTitleAction(const HierarchicalId& id, QAction* action) override;
        [[nodiscard]] MenuContainerInterface* optionsMenu(
            const HierarchicalId& id) override;

        [[nodiscard]] QStringList layouts() const override;
        bool saveLayoutAs(const QString& name) override;
        bool applyLayout(const QString& name) override;
        void applyDefaultLayout() override;
        [[nodiscard]] std::optional<QString> appliedLayout() const override;
        [[nodiscard]] bool isDefaultLayoutApplied() const override;
        bool renameLayout(const QString& name, const QString& newName) override;
        bool deleteLayout(const QString& name) override;

        /// Shows and focuses a Tool Window; unlike activate(), it leaves one
        /// that has the focus alone instead of hiding it.
        void focus(const HierarchicalId& id);
        /// Moves an edge of a shown Tool Window a step towards @p direction.
        void stretch(const HierarchicalId& id, ToolWindowStretch direction);
        /// Gives a shown Tool Window most of the main window, or its previous
        /// size back.
        void toggleMaximized(const HierarchicalId& id);
        /// The Window menu's commands whose shortcuts the view shows; the
        /// caller keeps owning them and withdraws them before they go away.
        void setCommandActions(const ToolWindowCommandActions& actions);

        /// Offers Help in the options menus of the registered Tool Windows
        /// whose Help Topic is available now, and stops offering it in the
        /// others; call it when the Plugins' help sites change.
        void refreshHelp();

        /// The Help Topics of the registered Tool Windows that have one.
        [[nodiscard]] std::vector<HelpTopicId> helpTopics() const;

        void onUserHidesToolWindow(const HierarchicalId& id) override;
        void onUserTogglesToolWindow(const HierarchicalId& id) override;
        void onUserMovesToolWindow(const HierarchicalId& id,
                                   ToolWindowPlace place) override;
        void onToolWindowFocused(const HierarchicalId& id) override;
        void onToolWindowResized(const HierarchicalId& id) override;
        void onUserWantsHelp(const HierarchicalId& id) override;
        void onUserRemovesFromBar(const HierarchicalId& id) override;
        void onUserChangesViewMode(const HierarchicalId& id,
                                   ToolWindowViewMode mode) override;
        void onUserStretchesToolWindow(const HierarchicalId& id,
                                       ToolWindowStretch direction) override;

    private:
        struct Entry
        {
            ToolWindowDescriptor descriptor;
            ToolWindowFactory factory;
            QAction* activateAction{nullptr};
            bool hasContent{false};
        };

        bool add(const ToolWindowDescriptor& descriptor,
                 ToolWindowFactory factory, QWidget* content);
        [[nodiscard]] bool canRegister(
            const ToolWindowDescriptor& descriptor) const;
        QAction* createActivateAction(const ToolWindowDescriptor& descriptor);
        void move(const HierarchicalId& id, ToolWindowPlace place);
        void createContentIfNeeded(Entry& entry);
        void setActive(const std::string& name);
        void setRemovedFromBar(const HierarchicalId& id, bool removed);
        void restoreArrangement();
        void saveArrangement();
        void restoreLayouts();
        void storeLayouts();
        /// The working arrangement, with the sizes the view has now.
        [[nodiscard]] ToolWindowArrangement currentArrangement();
        /// Gives every known Tool Window its state in @p target, or its
        /// defaults if @p target doesn't know it.
        void applyArrangement(
            const std::map<std::string, ToolWindowModel::State>& target);
        void applyPlacement(const HierarchicalId& id,
                            const ToolWindowModel::State& state);
        [[nodiscard]] static ToolWindowModel::State defaultState(
            const ToolWindowDescriptor& descriptor);

        [[nodiscard]] Entry* entry(const HierarchicalId& id);
        [[nodiscard]] const Entry* entry(const HierarchicalId& id) const;
        /// The entry of the model's @p name; warns and returns null if
        /// there is none, which would be a bug.
        [[nodiscard]] const Entry* registeredEntry(
            const std::string& name) const;
        [[nodiscard]] std::optional<HierarchicalId> registeredId(
            const std::string& name) const;
        /// The IDs of @p names, skipping (and warning about) unknown ones.
        [[nodiscard]] std::vector<HierarchicalId> registeredIds(
            const std::vector<std::string>& names) const;
        void warnUnknown(const std::string& name) const;

        ActionRegistryInterfacePtr m_actionRegistry;
        LoggerPtr m_logger;
        ToolWindowView* m_view{nullptr};
        SettingsInterface& m_settings;
        const ShowHelpUseCase& m_help;
        ToolWindowModel m_model;
        ToolWindowLayouts m_layouts;
        std::map<std::string, Entry> m_entries;
        DeferredSave m_arrangementSave{[this] {
            saveArrangement();
        }};
    };
} // namespace aide::core

#endif // AIDE_TOOL_WINDOW_MANAGER_HPP
