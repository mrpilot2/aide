#include "pluginchoices.hpp"

#include <algorithm>
#include <deque>
#include <set>

using aide::PluginId;
using aide::PluginRecord;
using aide::PluginState;
using aide::core::PendingChoices;
using aide::core::PluginChoiceCascade;

namespace
{
    const PluginRecord* find(const PluginId& id,
                             const std::vector<PluginRecord>& all)
    {
        const auto it = std::ranges::find_if(all, [&id](const auto& record) {
            return record.descriptor.id() == id;
        });
        return it == all.end() ? nullptr : &*it;
    }

    bool needs(const PluginRecord& dependent, const PluginId& id)
    {
        return std::ranges::any_of(
            dependent.descriptor.dependencies(), [&id](const auto& dependency) {
                return !dependency.optional && dependency.id == id;
            });
    }

    // Whether the Plugin can't run, whatever the user chooses.
    bool cannotRun(const PluginRecord* record,
                   const aide::PluginDependency& dependency)
    {
        if (record == nullptr || record->libraryPath.isEmpty()) { return true; }
        switch (record->state) {
        case PluginState::Invalid:
        case PluginState::Incompatible:
        case PluginState::Failed:
            return true;
        case PluginState::NotRunning:
        case PluginState::Running:
            break;
        }
        return !dependency.accepts(record->descriptor.version());
    }

} // namespace

bool aide::core::pendingOrEnabled(const PluginRecord& record,
                                  const PendingChoices& pending)
{
    if (record.required) { return true; }
    const auto it = pending.find(record.descriptor.id());
    return it == pending.end() ? record.enabled : it->second;
}

PluginChoiceCascade aide::core::disablingCascade(
    const PluginId& id, const std::vector<PluginRecord>& all)
{
    PluginChoiceCascade cascade{.changed   = {id},
                                .stopped   = {},
                                .cannotRun = {}};
    std::set<PluginId> visited{id};
    std::deque<PluginId> queue{id};
    while (!queue.empty()) {
        const auto current = queue.front();
        queue.pop_front();
        for (const auto& record : all) {
            const auto& dependent = record.descriptor.id();
            if (!needs(record, current) || !visited.insert(dependent).second) {
                continue;
            }
            queue.push_back(dependent);
            if (record.state == PluginState::Running) {
                cascade.stopped.push_back(dependent);
            }
        }
    }
    return cascade;
}

PluginChoiceCascade aide::core::enablingCascade(
    const PluginId& id, const std::vector<PluginRecord>& all,
    const PendingChoices& pending)
{
    PluginChoiceCascade cascade{.changed   = {id},
                                .stopped   = {},
                                .cannotRun = {}};
    std::set<PluginId> visited{id};
    std::deque<PluginId> queue{id};
    while (!queue.empty()) {
        const auto* current = find(queue.front(), all);
        queue.pop_front();
        if (current == nullptr) { continue; }
        for (const auto& dependency : current->descriptor.dependencies()) {
            if (dependency.optional || !visited.insert(dependency.id).second) {
                continue;
            }
            const auto* record = find(dependency.id, all);
            if (cannotRun(record, dependency)) {
                cascade.cannotRun.push_back(dependency.id);
                continue;
            }
            if (!pendingOrEnabled(*record, pending)) {
                cascade.changed.push_back(dependency.id);
            }
            queue.push_back(dependency.id);
        }
    }
    return cascade;
}
