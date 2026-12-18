#ifndef AIDE_TOOL_WINDOW_BAR_HPP
#define AIDE_TOOL_WINDOW_BAR_HPP

#include <QWidget>

#include <aide/toolwindowdescriptor.hpp>

class QAbstractButton;
class QBoxLayout;
class QFrame;

namespace aide::gui
{
    /**
     * @brief A Tool Window Bar: the buttons of the Tool Windows on one
     * Anchor, along that edge of the main window.
     *
     * The Primary Split's buttons come first (top, or left at Bottom), then a
     * separator, then the Secondary Split's. The separator shows only while
     * both Splits have buttons, the bar only while it has any or holds the
     * More Tool Windows button, which never hides; setShown() turns the bar
     * off as a whole. The bar lays
     * the buttons out and owns them; the docking view creates and updates
     * them.
     */
    class ToolWindowBar : public QWidget
    {
        Q_OBJECT
    public:
        explicit ToolWindowBar(ToolWindowAnchor anchor,
                               QWidget* parent = nullptr);

        /// Adds @p button at the end of @p split's group, or moves it there.
        void addButton(QAbstractButton* button, ToolWindowSplit split);

        /// Takes @p button out of the bar; the caller owns it again.
        void removeButton(QAbstractButton* button);

        /**
         * @brief Puts the More Tool Windows button @p button after the
         * Tool Window buttons, taking ownership of it. The bar then stays
         * visible even without Tool Window buttons.
         */
        void setMoreButton(QAbstractButton* button);

        /**
         * @brief Whether the bar may show at all ("Show tool window bars");
         * a hidden bar stays hidden however many buttons it gets.
         */
        void setShown(bool shown);

    private:
        /// Puts @p button at the end of @p buttons, one of the bar's groups.
        void place(QAbstractButton& button, QBoxLayout& buttons);
        void updateVisibility();
        [[nodiscard]] QBoxLayout* group(ToolWindowSplit split) const;

        ToolWindowAnchor m_anchor;
        QBoxLayout* m_primary{nullptr};
        QFrame* m_separator{nullptr};
        QBoxLayout* m_secondary{nullptr};
        QBoxLayout* m_more{nullptr};
        bool m_shown{true};
    };

    /// The three Tool Window Bars, owned by their parent widget.
    struct ToolWindowBars
    {
        ToolWindowBar* left{nullptr};
        ToolWindowBar* right{nullptr};
        ToolWindowBar* bottom{nullptr};

        [[nodiscard]] ToolWindowBar* at(ToolWindowAnchor anchor) const;
    };
} // namespace aide::gui

#endif // AIDE_TOOL_WINDOW_BAR_HPP
