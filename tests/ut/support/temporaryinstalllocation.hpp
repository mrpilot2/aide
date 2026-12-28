#ifndef AIDE_TEMPORARY_INSTALL_LOCATION_HPP
#define AIDE_TEMPORARY_INSTALL_LOCATION_HPP

#include <catch2/catch_test_macros.hpp>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QString>
#include <QTemporaryDir>

namespace aide::test
{
    /**
     * @brief An Install Location of its own for one test, into which it copies
     * the test plugins it needs. Deleted at the end, except on Windows, where
     * a library that was loaded can't be deleted before the process exits.
     */
    class TemporaryInstallLocation
    {
    public:
        TemporaryInstallLocation() { REQUIRE(m_dir.isValid()); }

        [[nodiscard]] QString path() const { return m_dir.path(); }

        /// Copies the folder aide_add_plugin() wrote for @p pluginId to
        /// @p folder, by default one named after the plugin; returns it.
        QString install(const QString& pluginId, const QString& folder = {})
        {
            return copyPlugin(AIDE_TEST_PLUGINS_DIR, pluginId, folder);
        }

        /// The same with the folder aide_install_plugin() wrote.
        QString copyInstalled(const QString& pluginId,
                              const QString& folder = {})
        {
            return copyPlugin(AIDE_TEST_INSTALLED_PLUGINS_DIR, pluginId,
                              folder);
        }

        /// Copies the library file @p source to @p folder under the name
        /// @p baseName; returns the new path.
        QString installLibrary(const QString& source, const QString& folder,
                               const QString& baseName)
        {
            REQUIRE(QDir{m_dir.path()}.mkpath(folder));
            const QString target = QDir::cleanPath(m_dir.filePath(folder)) +
                                   "/" + baseName + "." + pluginSuffix();
            REQUIRE(QFile::copy(source, target));
            return target;
        }

    private:
        QString copyPlugin(const QString& from, const QString& pluginId,
                           const QString& folder)
        {
            const QDir source{from + "/" + pluginId};
            const auto target =
                m_dir.filePath(folder.isEmpty() ? pluginId : folder);
            REQUIRE(QDir{}.mkpath(target));

            const auto files = source.entryInfoList(QDir::Files);
            REQUIRE_FALSE(files.isEmpty());
            for (const auto& file : files) {
                REQUIRE(QFile::copy(file.filePath(),
                                    target + "/" + file.fileName()));
            }
            return target;
        }

        // The suffix of plugin libraries on this platform.
        static QString pluginSuffix()
        {
            const QDir plugin{AIDE_TEST_PLUGINS_DIR "/test.minimal"};
            return plugin.entryInfoList(QDir::Files).constFirst().suffix();
        }

        QTemporaryDir m_dir;
    };
} // namespace aide::test

#endif // AIDE_TEMPORARY_INSTALL_LOCATION_HPP
