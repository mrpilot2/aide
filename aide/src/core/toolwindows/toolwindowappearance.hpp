#ifndef AIDE_TOOL_WINDOW_APPEARANCE_HPP
#define AIDE_TOOL_WINDOW_APPEARANCE_HPP

namespace aide
{
    class SettingsInterface;
} // namespace aide

namespace aide::core
{
    class ToolWindowView;

    /**
     * @brief How the Tool Window Bars look and how the six places are laid
     * out: the options of the Appearance page's Tool Windows section.
     */
    struct ToolWindowAppearance
    {
        /// The Tool Window Bars are shown.
        bool showBars{true};
        /// Bar buttons show the Tool Window's name under the icon.
        bool showNames{false};
        /// Left Primary and Secondary sit side by side instead of stacked.
        bool sideBySideLeft{false};
        /// Right Primary and Secondary sit side by side instead of stacked.
        bool sideBySideRight{false};
        /// Left and Right span the full height; Bottom sits between them.
        bool widescreen{false};
        /// Each Tool Window keeps its own size; otherwise the Tool Windows
        /// of a Split share one.
        bool sizePerToolWindow{true};

        bool operator==(const ToolWindowAppearance& rhs) const = default;
    };

    /**
     * @brief Keeps the ToolWindowAppearance in the settings and in effect on
     * the Tool Window view.
     *
     * The constructor reads the stored appearance and applies it to the
     * view; apply() stores and applies a new one.
     */
    class ToolWindowAppearanceSettings
    {
    public:
        /// @p view and @p settings must outlive this object.
        ToolWindowAppearanceSettings(ToolWindowView& view,
                                     SettingsInterface& settings);

        [[nodiscard]] const ToolWindowAppearance& current() const;

        void apply(const ToolWindowAppearance& appearance);

    private:
        ToolWindowView& m_view;
        SettingsInterface& m_settings;
        ToolWindowAppearance m_current;
    };
} // namespace aide::core

#endif // AIDE_TOOL_WINDOW_APPEARANCE_HPP
