#ifndef AIDE_TOOL_WINDOW_BAR_BUTTON_HPP
#define AIDE_TOOL_WINDOW_BAR_BUTTON_HPP

#include <QToolButton>

namespace aide::gui
{
    /**
     * @brief A flat, rounded button on a Tool Window Bar.
     *
     * Has no frame: only a fill behind the icon or text, neutral while the
     * button is checked (its Tool Window is visible) or hovered, in the
     * palette's highlight colour while its Tool Window is the Active Tool
     * Window. Never takes the keyboard focus.
     *
     * Unless it shows its Tool Window's name, it is a square of the same
     * size whatever the style would make of its icon or letter, so all
     * buttons on a bar line up.
     */
    class ToolWindowBarButton : public QToolButton
    {
        Q_OBJECT
        Q_PROPERTY(bool activeToolWindow READ isActiveToolWindow WRITE
                       setActiveToolWindow)
    public:
        explicit ToolWindowBarButton(QWidget* parent = nullptr);

        /// Whether the button's Tool Window is the Active Tool Window.
        [[nodiscard]] bool isActiveToolWindow() const;
        void setActiveToolWindow(bool active);

        /// Whether the button shows its Tool Window's name, and so takes
        /// the size its label needs.
        void setShowsName(bool showsName);

        /// The same square for every button that shows no name; else at
        /// least that square.
        [[nodiscard]] QSize sizeHint() const override;

    protected:
        void paintEvent(QPaintEvent* event) override;

    private:
        bool m_activeToolWindow{false};
        bool m_showsName{false};
    };
} // namespace aide::gui

#endif // AIDE_TOOL_WINDOW_BAR_BUTTON_HPP
