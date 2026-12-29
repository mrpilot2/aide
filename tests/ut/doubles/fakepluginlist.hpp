#ifndef AIDE_TEST_FAKE_PLUGIN_LIST_HPP
#define AIDE_TEST_FAKE_PLUGIN_LIST_HPP

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

#include <aide/pluginlistinterface.hpp>

#include "settings/plugins/pluginchoices.hpp"

namespace aide::test
{
    // A PluginListInterface whose Plugins the test sets; changeState()
    // emits pluginStateChanged() as PluginManager does after a change.
    // Applying choices records them, takes them over into the Plugins and
    // returns what the test set in nextResult.
    class FakePluginList
        : public PluginListInterface
        , public core::PluginChoiceApplier
    {
    public:
        explicit FakePluginList(std::vector<PluginRecord> plugins = {})
            : m_plugins{std::move(plugins)}
        {}

        [[nodiscard]] std::vector<PluginRecord> plugins() const override
        {
            return m_plugins;
        }

        [[nodiscard]] std::optional<PluginRecord> plugin(
            const PluginId& id) const override
        {
            const auto it =
                std::ranges::find_if(m_plugins, [&id](const auto& record) {
                    return record.descriptor.id() == id;
                });
            if (it == m_plugins.end()) { return std::nullopt; }
            return *it;
        }

        [[nodiscard]] core::AppliedChoices applyChoices(
            const core::PendingChoices& choices) override
        {
            m_applied.push_back(choices);
            for (const auto& [id, enabled] : choices) {
                if (auto* record = find(id)) {
                    record->enabled         = enabled;
                    record->restartRequired = m_restartRequiredOnApply;
                    record->state           = enabled ? PluginState::Running
                                                      : PluginState::NotRunning;
                }
                emit pluginStateChanged(id);
            }
            return m_nextResult;
        }

        void changeState(const PluginId& id, PluginState state,
                         const QString& reason = {})
        {
            for (auto& record : m_plugins) {
                if (record.descriptor.id() == id) {
                    record.state  = state;
                    record.reason = reason;
                }
            }
            emit pluginStateChanged(id);
        }

        // Every call of applyChoices(), in order.
        [[nodiscard]] const std::vector<core::PendingChoices>& applied() const
        {
            return m_applied;
        }

        // What the next applyChoices() returns.
        void setNextResult(core::AppliedChoices result)
        {
            m_nextResult = std::move(result);
        }

        // What applied Plugins get as restartRequired.
        void setRestartRequiredOnApply(bool restartRequired)
        {
            m_restartRequiredOnApply = restartRequired;
        }

    private:
        PluginRecord* find(const PluginId& id)
        {
            const auto it =
                std::ranges::find_if(m_plugins, [&id](const auto& record) {
                    return record.descriptor.id() == id;
                });
            return it == m_plugins.end() ? nullptr : &*it;
        }

        std::vector<PluginRecord> m_plugins;
        std::vector<core::PendingChoices> m_applied;
        core::AppliedChoices m_nextResult;
        bool m_restartRequiredOnApply{false};
    };
} // namespace aide::test

#endif // AIDE_TEST_FAKE_PLUGIN_LIST_HPP
