#ifndef AIDE_TEST_FAKE_PLUGIN_LIST_HPP
#define AIDE_TEST_FAKE_PLUGIN_LIST_HPP

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

#include <aide/pluginlistinterface.hpp>

namespace aide::test
{
    // A PluginListInterface whose Plugins the test sets; changeState()
    // emits pluginStateChanged() as PluginManager does after a change.
    class FakePluginList : public PluginListInterface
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

    private:
        std::vector<PluginRecord> m_plugins;
    };
} // namespace aide::test

#endif // AIDE_TEST_FAKE_PLUGIN_LIST_HPP
