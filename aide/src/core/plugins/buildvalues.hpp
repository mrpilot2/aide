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
        /// What it is, for the user and the log, e.g. "Qt".
        QString name;
        /// The values of aIDE and of the Plugin; empty if there is none.
        QString expected;
        QString found;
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

    /// The mismatch as a sentence for the user, in the application's language.
    [[nodiscard]] QString describe(const BuildValueMismatch& mismatch);
} // namespace aide::core

#endif // AIDE_BUILD_VALUES_HPP
