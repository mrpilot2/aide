#ifndef AIDE_BUILD_VALUES_HPP
#define AIDE_BUILD_VALUES_HPP

#include <vector>

#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <aide/pluginsdkinfo.hpp>

namespace aide::core
{
    enum class BuildValueKind
    {
        /// The application a Plugin was built for.
        ApplicationId,
        /// The application's Plugin API Version.
        PluginApiVersion,
        /// The version of aIDE or a library.
        LibraryVersion,
        CompilerSetting,
    };

    /// Something a Plugin was built for or with that differs from the running
    /// application.
    struct BuildValueMismatch
    {
        /// What it is, for the log, e.g. "Qt".
        const char* name{nullptr};
        /// The values of the application and of the Plugin; empty if there is
        /// none.
        QString expected;
        QString found;
        BuildValueKind kind{};
    };

    /**
     * @brief The versions and compiler settings this aIDE was built with, as
     * recorded by aide_record_build_values(). aide_add_plugin() writes the same
     * object into a Plugin's metadata, under the key "buildValues", and adds
     * what the Plugin SDK declares, see withPluginSdk().
     */
    [[nodiscard]] QJsonObject aideBuildValues();

    /// @p buildValues with the application ID and the Plugin API Version.
    [[nodiscard]] QJsonObject withPluginSdk(QJsonObject buildValues,
                                            const PluginSdkInfo& sdk);

    /**
     * @brief The values that must be equal for a Plugin to run but aren't, the
     * most telling one first. "aideRevision" and "compiler" may differ.
     */
    [[nodiscard]] std::vector<BuildValueMismatch> compareBuildValues(
        const QJsonObject& expected, const QJsonObject& found);

    /// Why a Plugin with these mismatches, at least one, can't run, for a user
    /// who doesn't know compiler settings.
    /// @param applicationName the running application's display name.
    [[nodiscard]] QString plainReason(
        const std::vector<BuildValueMismatch>& mismatches,
        const QString& applicationName);

    /// The mismatches that plainReason() doesn't tell, with their values, for
    /// the user.
    /// @param applicationName the running application's display name.
    [[nodiscard]] QStringList furtherReasons(
        const std::vector<BuildValueMismatch>& mismatches,
        const QString& applicationName);

    /// The mismatch with its values, for the log.
    [[nodiscard]] QString logText(const BuildValueMismatch& mismatch);
} // namespace aide::core

#endif // AIDE_BUILD_VALUES_HPP
