#ifndef AIDE_BUILD_VALUES_HPP
#define AIDE_BUILD_VALUES_HPP

#include <vector>

#include <QJsonObject>
#include <QString>

namespace aide::core
{
    /// Something a Plugin was built with that differs from what aIDE was built
    /// with.
    struct BuildValueMismatch
    {
        /// What it is, for the log, e.g. "Qt".
        const char* name{nullptr};
        /// The values of aIDE and of the Plugin; empty if there is none.
        QString expected;
        QString found;
        /// Whether these are versions; otherwise compiler settings.
        bool isVersion{false};
    };

    /**
     * @brief The versions and compiler settings this aIDE was built with, as
     * recorded by aide_record_build_values(). aide_add_plugin() writes the same
     * object into a Plugin's metadata, under the key "buildValues".
     */
    [[nodiscard]] QJsonObject aideBuildValues();

    /**
     * @brief The values that must be equal for a Plugin to run but aren't, the
     * most telling one first. "aideRevision" and "compiler" may differ.
     */
    [[nodiscard]] std::vector<BuildValueMismatch> compareBuildValues(
        const QJsonObject& expected, const QJsonObject& found);

    /// The mismatch with its values, for the user, in the application's
    /// language.
    [[nodiscard]] QString describe(const BuildValueMismatch& mismatch);

    /// Why a Plugin with these mismatches, at least one, can't run, for a user
    /// who doesn't know compiler settings.
    [[nodiscard]] QString plainReason(
        const std::vector<BuildValueMismatch>& mismatches);

    /// The mismatch with its values, for the log.
    [[nodiscard]] QString logText(const BuildValueMismatch& mismatch);
} // namespace aide::core

#endif // AIDE_BUILD_VALUES_HPP
