#ifndef AIDE_TOOL_WINDOW_MANAGER_HPP
#define AIDE_TOOL_WINDOW_MANAGER_HPP

#include <map>
#include <string>

#include <aide/actionregistryinterface.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "showhelpusecase.hpp"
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
     * written by saveArrangement(). A Tool Window ID's stored state is
     * applied when that ID is registered, whenever that is, and states of
     * IDs not registered in a session are kept.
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

        /// Writes the working arrangement to the settings (on exit).
        void saveArrangement();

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
        bool addTitleAction(const HierarchicalId& id, QAction* action) override;
        [[nodiscard]] MenuContainerInterface* optionsMenu(
            const HierarchicalId& id) override;

        /// The Help Topics of the registered Tool Windows that have one.
        [[nodiscard]] std::vector<HelpTopicId> helpTopics() const;

        void onUserHidesToolWindow(const HierarchicalId& id) override;
        void onUserTogglesToolWindow(const HierarchicalId& id) override;
        void onUserMovesToolWindow(const HierarchicalId& id,
                                   ToolWindowPlace place) override;
        void onToolWindowFocused(const HierarchicalId& id) override;
        void onUserWantsHelp(const HierarchicalId& id) override;
        void onUserRemovesFromBar(const HierarchicalId& id) override;
        void onUserChangesViewMode(const HierarchicalId& id,
                                   ToolWindowViewMode mode) override;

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

        [[nodiscard]] Entry* entry(const HierarchicalId& id);
        [[nodiscard]] const Entry* entry(const HierarchicalId& id) const;

        ActionRegistryInterfacePtr m_actionRegistry;
        LoggerPtr m_logger;
        ToolWindowView* m_view{nullptr};
        SettingsInterface& m_settings;
        const ShowHelpUseCase& m_help;
        ToolWindowModel m_model;
        std::map<std::string, Entry> m_entries;
    };
} // namespace aide::core

#endif // AIDE_TOOL_WINDOW_MANAGER_HPP
