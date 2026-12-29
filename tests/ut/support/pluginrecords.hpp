#ifndef AIDE_TEST_PLUGIN_RECORDS_HPP
#define AIDE_TEST_PLUGIN_RECORDS_HPP

#include <utility>

#include <QString>
#include <QVersionNumber>

#include <aide/plugindescriptor.hpp>
#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>

namespace aide::test
{
    // A Plugin as PluginListInterface lists it: in folder /plugins/<id>,
    // version 1.2.3 by Acme, running unless the caller changes it.
    inline PluginRecord pluginRecord(const QString& id, const QString& name,
                                     PluginDescriptor::OptionalFields optional)
    {
        constexpr int major{1};
        constexpr int minor{2};
        constexpr int patch{3};
        return PluginRecord{
            .libraryPath = "/plugins/" + id + "/lib" + id + ".so",
            .descriptor  = PluginDescriptor{PluginId{id}, name,
                                           QVersionNumber{major, minor, patch},
                                           "Acme", std::move(optional)},
            .state       = PluginState::Running,
            .reason      = {},
            .details     = {},
            .enabled     = true,
            .required    = false};
    }

    inline PluginRecord pluginRecord(const QString& id, const QString& name,
                                     QString group       = {},
                                     QString description = {})
    {
        PluginDescriptor::OptionalFields optional;
        optional.group       = std::move(group);
        optional.description = std::move(description);
        return pluginRecord(id, name, std::move(optional));
    }

    inline PluginRecord withState(PluginRecord record, PluginState state,
                                  QString reason = {})
    {
        record.state  = state;
        record.reason = std::move(reason);
        return record;
    }

    // A Plugin the user or the client disabled.
    inline PluginRecord disabled(PluginRecord record)
    {
        record.state   = PluginState::NotRunning;
        record.enabled = false;
        return record;
    }

    // A Required Plugin that wasn't found, as PluginManager lists it.
    inline PluginRecord missingRequiredPlugin(const QString& id)
    {
        return PluginRecord{
            .libraryPath = {},
            .descriptor  = PluginDescriptor{PluginId{id}, {}, {}, {}},
            .state       = PluginState::NotRunning,
            .reason      = "Not installed",
            .details     = {},
            .enabled     = true,
            .required    = true};
    }
} // namespace aide::test

#endif // AIDE_TEST_PLUGIN_RECORDS_HPP
