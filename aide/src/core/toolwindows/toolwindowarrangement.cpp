#include "toolwindowarrangement.hpp"

#include <algorithm>
#include <array>
#include <utility>

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QString>

using aide::ToolWindowAnchor;
using aide::ToolWindowSplit;
using aide::ToolWindowViewMode;
using aide::core::ToolWindowArrangement;
using aide::core::ToolWindowModel;
using aide::core::ToolWindowPlace;

namespace
{
    constexpr auto VERSION_KEY{"version"};
    constexpr auto TOOL_WINDOWS_KEY{"toolWindows"};
    constexpr auto ANCHOR_KEY{"anchor"};
    constexpr auto SPLIT_KEY{"split"};
    constexpr auto VISIBLE_KEY{"visible"};
    constexpr auto SIZE_KEY{"size"};
    // Added after version 1 without a version change: missing means false.
    constexpr auto REMOVED_FROM_BAR_KEY{"removedFromBar"};
    // Added after version 1 without a version change: missing means Dock
    // Pinned.
    constexpr auto VIEW_MODE_KEY{"viewMode"};

    constexpr std::array<std::pair<ToolWindowAnchor, const char*>, 3> ANCHORS{{
        {ToolWindowAnchor::Left, "left"},
        {ToolWindowAnchor::Right, "right"},
        {ToolWindowAnchor::Bottom, "bottom"},
    }};
    constexpr std::array<std::pair<ToolWindowSplit, const char*>, 2> SPLITS{{
        {ToolWindowSplit::Primary, "primary"},
        {ToolWindowSplit::Secondary, "secondary"},
    }};
    constexpr std::array<std::pair<ToolWindowViewMode, const char*>, 4>
        VIEW_MODES{{
            {ToolWindowViewMode::DockPinned, "dockPinned"},
            {ToolWindowViewMode::DockUnpinned, "dockUnpinned"},
            {ToolWindowViewMode::Float, "float"},
            {ToolWindowViewMode::Window, "window"},
        }};

    template <typename Enum, std::size_t N>
    QString nameOf(const std::array<std::pair<Enum, const char*>, N>& names,
                   Enum value)
    {
        const auto it = std::ranges::find(names, value,
                                          &std::pair<Enum, const char*>::first);
        return it != names.end() ? QString::fromLatin1(it->second) : QString{};
    }

    template <typename Enum, std::size_t N>
    std::optional<Enum> valueOf(
        const std::array<std::pair<Enum, const char*>, N>& names,
        const QJsonValue& json)
    {
        const auto text = json.toString();
        const auto it =
            std::ranges::find_if(names, [&text](const auto& entry) noexcept {
                return text == QLatin1String(entry.second);
            });
        return it != names.end() ? std::optional{it->first} : std::nullopt;
    }

    std::optional<ToolWindowModel::State> stateFrom(const QJsonValue& json)
    {
        if (!json.isObject()) { return {}; }
        const auto object = json.toObject();

        const auto anchor  = valueOf(ANCHORS, object.value(ANCHOR_KEY));
        const auto split   = valueOf(SPLITS, object.value(SPLIT_KEY));
        const auto visible = object.value(VISIBLE_KEY);
        if (!anchor || !split || !visible.isBool()) { return {}; }

        ToolWindowModel::State state{
            .place   = ToolWindowPlace{.anchor = *anchor, .split = *split},
            .visible = visible.toBool(),
            .size    = std::nullopt,
            .removedFromBar = false,
            .viewMode       = ToolWindowViewMode::DockPinned};
        if (const auto size = object.value(SIZE_KEY); !size.isUndefined()) {
            const int pixels = size.toInt(-1);
            if (!size.isDouble() || pixels <= 0) { return {}; }
            state.size = pixels;
        }
        if (const auto removed = object.value(REMOVED_FROM_BAR_KEY);
            !removed.isUndefined()) {
            if (!removed.isBool()) { return {}; }
            state.removedFromBar = removed.toBool();
        }
        if (const auto mode = object.value(VIEW_MODE_KEY);
            !mode.isUndefined()) {
            const auto viewMode = valueOf(VIEW_MODES, mode);
            if (!viewMode) { return {}; }
            state.viewMode = *viewMode;
        }
        return state;
    }
} // namespace

QByteArray ToolWindowArrangement::toJson() const
{
    return QJsonDocument{toJsonObject()}.toJson(QJsonDocument::Compact);
}

QJsonObject ToolWindowArrangement::toJsonObject() const
{
    QJsonObject entries;
    for (const auto& [id, state] : toolWindows) {
        QJsonObject entry{
            {ANCHOR_KEY, nameOf(ANCHORS, state.place.anchor)},
            {SPLIT_KEY, nameOf(SPLITS, state.place.split)},
            {VISIBLE_KEY, state.visible},
        };
        if (state.size.has_value()) { entry.insert(SIZE_KEY, *state.size); }
        if (state.removedFromBar) { entry.insert(REMOVED_FROM_BAR_KEY, true); }
        if (state.viewMode != ToolWindowViewMode::DockPinned) {
            entry.insert(VIEW_MODE_KEY, nameOf(VIEW_MODES, state.viewMode));
        }
        entries.insert(QString::fromStdString(id), entry);
    }
    return QJsonObject{{VERSION_KEY, VERSION}, {TOOL_WINDOWS_KEY, entries}};
}

std::optional<ToolWindowArrangement> ToolWindowArrangement::fromJson(
    const QByteArray& json, std::string& error)
{
    QJsonParseError parseError{};
    const auto document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        error = "it is not readable";
        return {};
    }
    return fromJsonObject(document.object(), error);
}

std::optional<ToolWindowArrangement> ToolWindowArrangement::fromJsonObject(
    const QJsonObject& root, std::string& error)
{
    if (root.value(VERSION_KEY).toInt(-1) != VERSION) {
        error = "its version is not " + std::to_string(VERSION);
        return {};
    }

    const auto entries = root.value(TOOL_WINDOWS_KEY);
    if (!entries.isObject()) {
        error = "it has no Tool Windows";
        return {};
    }

    ToolWindowArrangement arrangement;
    const auto object = entries.toObject();
    for (auto it = object.begin(); it != object.end(); ++it) {
        const auto state = stateFrom(it.value());
        if (!state) {
            error = R"(the entry of ")" + it.key().toStdString() +
                    R"(" is not readable)";
            return {};
        }
        arrangement.toolWindows.emplace(it.key().toStdString(), *state);
    }
    return arrangement;
}
