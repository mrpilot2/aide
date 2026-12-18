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

        /// At least a square that is the same for every button.
        [[nodiscard]] QSize sizeHint() const override;

    protected:
        void paintEvent(QPaintEvent* event) override;

    private:
        bool m_activeToolWindow{false};
    };
} // namespace aide::gui

#endif // AIDE_TOOL_WINDOW_BAR_BUTTON_HPP
