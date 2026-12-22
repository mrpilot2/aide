#ifndef AIDE_TOOL_WINDOW_DESCRIPTOR_HPP
#define AIDE_TOOL_WINDOW_DESCRIPTOR_HPP

#include <memory>
#include <optional>

#include <QIcon>
#include <QKeySequence>
#include <QString>

#include <aide/aidecore_export.h>
#include <aide/helptopicid.hpp>
#include <aide/hierarchicalid.hpp>

namespace aide
{
    /// The main-window edge a Tool Window belongs to.
    enum class ToolWindowAnchor
    {
        Left,
        Right,
        Bottom,
    };

    /**
     * @brief The half of an Anchor a Tool Window lives in.
     *
     * Primary is the top half of the Left and Right Anchors and the left half
     * of the Bottom Anchor; Secondary is the other half.
     */
    enum class ToolWindowSplit
    {
        Primary,
        Secondary,
    };

    /// One of the six places a Tool Window can live: an Anchor and a Split.
    struct ToolWindowPlace
    {
        ToolWindowAnchor anchor{ToolWindowAnchor::Left};
        ToolWindowSplit split{ToolWindowSplit::Primary};

        bool operator==(const ToolWindowPlace& rhs) const = default;
    };

    /**
     * @brief How a Tool Window is presented relative to the central area.
     *
     * In every View Mode the Tool Window keeps its Anchor and Split: its
     * Tool Window Bar button stays there, and it counts as the visible Tool
     * Window of its place.
     */
    enum class ToolWindowViewMode
    {
        /// Docked at its place; stays open while the user works elsewhere.
        DockPinned,
        /// Slides over the central area from its Anchor's edge and hides
        /// itself when the keyboard focus leaves it.
        DockUnpinned,
        /// A separate window that stays above the main window.
        Float,
        /// An ordinary top-level window.
        Window,
    };

    /**
     * @brief Everything the Tool Window Manager needs to know about a Tool
     * Window before its content exists: its Tool Window ID, title and
     * defaults.
     *
     * Only the ID and the title are required. Every setter returns *this so
     * a descriptor can be built in one expression:
     *
     * @code
     * aide::ToolWindowDescriptor{aide::HierarchicalId("Project"),
     * tr("Project")} .setDefaultPlace(aide::ToolWindowAnchor::Left,
     *                      aide::ToolWindowSplit::Primary)
     *     .setInitiallyVisible(true)
     *     .setDefaultShortcut(QKeySequence(Qt::ALT | Qt::Key_1));
     * @endcode
     *
     * Like ApplicationConfig it is a copyable value with a private
     * implementation, so new options can be added without breaking clients.
     */
    class AIDECORE_EXPORT ToolWindowDescriptor
    {
    public:
        /**
         * @param id    the Tool Window ID. It names the window's activate
         *              action in the Keymap and its stored placement, so
         *              keep it stable across releases. Like every
         *              HierarchicalId it keeps pointers to its level strings,
         *              which must outlive the registration (string literals
         *              do).
         * @param title the translated title shown in the title bar.
         */
        ToolWindowDescriptor(HierarchicalId id, QString title);
        ~ToolWindowDescriptor();

        ToolWindowDescriptor(const ToolWindowDescriptor& other);
        ToolWindowDescriptor& operator=(const ToolWindowDescriptor& other);
        ToolWindowDescriptor(ToolWindowDescriptor&& other) noexcept;
        ToolWindowDescriptor& operator=(ToolWindowDescriptor&& other) noexcept;

        [[nodiscard]] const HierarchicalId& id() const;

        [[nodiscard]] const QString& title() const;

        /// Optional icon; defaults to none.
        ToolWindowDescriptor& setIcon(const QIcon& icon);
        [[nodiscard]] const QIcon& icon() const;

        /**
         * @brief Where the Tool Window lives the first time it is
         * registered; defaults to Left, Primary.
         */
        ToolWindowDescriptor& setDefaultPlace(ToolWindowAnchor anchor,
                                              ToolWindowSplit split);
        [[nodiscard]] ToolWindowAnchor defaultAnchor() const;
        [[nodiscard]] ToolWindowSplit defaultSplit() const;

        /// Whether the Tool Window is shown when registered; defaults to false.
        ToolWindowDescriptor& setInitiallyVisible(bool visible);
        [[nodiscard]] bool isInitiallyVisible() const;

        /**
         * @brief Size in pixels across its Anchor: the width at Left and
         * Right, the height at Bottom. Defaults to none, which leaves the
         * size to the docking layout.
         */
        ToolWindowDescriptor& setInitialSize(int size);
        [[nodiscard]] std::optional<int> initialSize() const;

        /**
         * @brief Default shortcut of the window's activate action; the user
         * can change it in the Keymap. Defaults to none.
         */
        ToolWindowDescriptor& setDefaultShortcut(const QKeySequence& shortcut);
        [[nodiscard]] const QKeySequence& defaultShortcut() const;

        /// Help Topic of the Tool Window; defaults to none.
        ToolWindowDescriptor& setHelpTopic(const HelpTopicId& topic);
        [[nodiscard]] const HelpTopicId& helpTopic() const;

    private:
        class Impl;
        std::unique_ptr<Impl> m_impl;
    };
} // namespace aide

#endif // AIDE_TOOL_WINDOW_DESCRIPTOR_HPP
