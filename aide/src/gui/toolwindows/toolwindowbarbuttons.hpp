#ifndef AIDE_TOOL_WINDOW_BAR_BUTTONS_HPP
#define AIDE_TOOL_WINDOW_BAR_BUTTONS_HPP

#include <functional>
#include <vector>

#include <QObject>
#include <QPointer>
#include <QString>

#include <aide/toolwindowdescriptor.hpp>

#include "toolwindowbar.hpp"
#include "toolwindowbarbutton.hpp"
#include "toolwindowentry.hpp"

class QAction;
class QMenu;
class QToolButton;

namespace aide::gui
{
    /**
     * @brief The Tool Window buttons on the three Tool Window Bars, and the
     * More Tool Windows button ("⋯") on the Left bar.
     *
     * A button is checked while its Tool Window is visible, stands out more
     * while it is the Active Tool Window, and shows its icon (or first
     * letter) and, optionally, its title. A Tool Window
     * removed from its bar has no button there; the More Tool Windows button
     * lists it with its activate action instead.
     */
    class ToolWindowBarButtons : public QObject
    {
        Q_OBJECT
    public:
        /// @p removedActions returns the activate actions of the Tool
        /// Windows removed from their bars.
        ToolWindowBarButtons(
            ToolWindowBars bars,
            std::function<std::vector<QAction*>()> removedActions);

        /// A new button for @p descriptor, on no bar yet; see move().
        [[nodiscard]] static ToolWindowBarButton* create(
            const ToolWindowDescriptor& descriptor, bool showName);
        /// Puts @p bar's button on the bar of @p place, or hides it if it
        /// was removed from its bar.
        void move(ToolWindowEntry::Bar& bar, core::ToolWindowPlace place) const;
        /// Takes @p bar's button off its bar and deletes it later.
        void remove(ToolWindowEntry::Bar& bar) const;
        /// Shows or hides all three bars.
        void setBarsShown(bool shown) const;

        static void setChecked(const ToolWindowEntry::Bar& bar, bool checked);
        /// Whether @p bar's Tool Window is the Active Tool Window.
        static void setActive(const ToolWindowEntry::Bar& bar, bool active);
        static void style(ToolWindowBarButton& button, const QString& title,
                          bool showName);
        /// The title and current shortcut of @p activateAction.
        static void updateToolTip(const ToolWindowEntry::Bar& bar,
                                  const QAction* activateAction);

    private:
        void createMoreButton();
        void fillMoreMenu();

        ToolWindowBars m_bars;
        std::function<std::vector<QAction*>()> m_removedActions;
        QPointer<QMenu> m_moreMenu;
    };
} // namespace aide::gui

#endif // AIDE_TOOL_WINDOW_BAR_BUTTONS_HPP
