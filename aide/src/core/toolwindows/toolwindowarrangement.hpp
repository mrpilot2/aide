#ifndef AIDE_TOOL_WINDOW_ARRANGEMENT_HPP
#define AIDE_TOOL_WINDOW_ARRANGEMENT_HPP

#include <map>
#include <optional>
#include <string>

#include <QByteArray>
#include <QJsonObject>

#include "toolwindowmodel.hpp"

namespace aide::core
{
    /**
     * @brief A Tool Window arrangement in its stored, versioned form.
     *
     * Holds the state of every Tool Window ID it knows, registered or not,
     * keyed by the ID's name(). Stored as JSON:
     * `{"version": 1, "toolWindows": {"<id>": {"anchor": "left",
     * "split": "primary", "visible": true, "size": 250,
     * "removedFromBar": true}}}`; "size" and "removedFromBar" (false when
     * missing) are optional. Later features add fields to an entry; a reader
     * ignores fields it doesn't know.
     */
    struct ToolWindowArrangement
    {
        static constexpr int VERSION{1};

        std::map<std::string, ToolWindowModel::State> toolWindows;

        [[nodiscard]] QByteArray toJson() const;

        /// The JSON object toJson() writes, for embedding in other JSON.
        [[nodiscard]] QJsonObject toJsonObject() const;

        /**
         * @brief Reads an arrangement written by toJson().
         * @return nothing if @p json is unreadable or of another version;
         *         @p error then says why.
         */
        static std::optional<ToolWindowArrangement> fromJson(
            const QByteArray& json, std::string& error);

        /// Reads an object written by toJsonObject(); see fromJson().
        static std::optional<ToolWindowArrangement> fromJsonObject(
            const QJsonObject& root, std::string& error);
    };
} // namespace aide::core

#endif // AIDE_TOOL_WINDOW_ARRANGEMENT_HPP
