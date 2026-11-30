#ifndef AIDE_TOOL_WINDOW_LAYOUTS_HPP
#define AIDE_TOOL_WINDOW_LAYOUTS_HPP

#include <optional>
#include <string>
#include <vector>

#include <QByteArray>
#include <QString>
#include <QStringList>

#include "toolwindowarrangement.hpp"

namespace aide::core
{
    /**
     * @brief The saved Tool Window Layouts and which layout was applied
     * last, in their stored, versioned form.
     *
     * Stored as JSON: `{"version": 1, "layouts": [{"name": "Debugging",
     * "arrangement": <a ToolWindowArrangement>}], "applied": "default"}`.
     * "applied" is "default", `{"layout": "<name>"}` or missing when no
     * layout was applied. Each arrangement keeps its own version, so a
     * layout follows the arrangement format's additive changes.
     */
    class ToolWindowLayouts
    {
    public:
        static constexpr int VERSION{1};

        /// The names of the layouts, in the order they were added.
        [[nodiscard]] QStringList names() const;

        [[nodiscard]] const ToolWindowArrangement* find(
            const QString& name) const;

        /// Whether a new layout can be called @p name: not empty once
        /// trimmed, and not taken by another layout.
        [[nodiscard]] bool isAvailable(const QString& name) const;

        /// Adds a layout named @p name, trimmed, if the name is available.
        bool add(const QString& name, ToolWindowArrangement arrangement);

        /// Renames layout @p name to @p newName, trimmed, if that is
        /// available; the applied layout stays applied under its new name.
        bool rename(const QString& name, const QString& newName);

        /// Removes layout @p name; if it was applied, none is any more.
        bool remove(const QString& name);

        void setDefaultApplied();
        /// Marks layout @p name applied; ignored if there is none.
        void setApplied(const QString& name);

        [[nodiscard]] bool isDefaultApplied() const;
        [[nodiscard]] std::optional<QString> applied() const;

        [[nodiscard]] QByteArray toJson() const;

        /**
         * @brief Reads layouts written by toJson().
         * @return nothing if @p json is unreadable or of another version;
         *         @p error then says why.
         */
        static std::optional<ToolWindowLayouts> fromJson(const QByteArray& json,
                                                         std::string& error);

    private:
        struct Layout
        {
            QString name;
            ToolWindowArrangement arrangement;
        };

        [[nodiscard]] std::vector<Layout>::iterator layout(const QString& name);
        [[nodiscard]] std::vector<Layout>::const_iterator layout(
            const QString& name) const;

        std::vector<Layout> m_layouts;
        bool m_defaultApplied{false};
        std::optional<QString> m_applied;
    };
} // namespace aide::core

#endif // AIDE_TOOL_WINDOW_LAYOUTS_HPP
