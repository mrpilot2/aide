#ifndef AIDE_STANDARD_PATHS_TEST_GUARDS_HPP
#define AIDE_STANDARD_PATHS_TEST_GUARDS_HPP

#include <string>
#include <utility>

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QStandardPaths>
#include <QString>
#include <QUuid>

namespace aide::test
{
    // The prefix LoggerFactory writes to std::cerr whenever it cannot create a
    // log directory - what a BlockedStandardLocationGuard provokes.
    inline constexpr const char* kLogDirectoryCreationFailure{
        "Could not create standard log directory"};

    // Restores an environment variable to whatever it was before the test
    // touched it, even if a REQUIRE() aborts the test case early.
    class EnvVarGuard
    {
    public:
        EnvVarGuard(std::string name, const QString& value)
            : m_name{std::move(name)}
            , m_hadPrevious{qEnvironmentVariableIsSet(m_name.c_str())}
            , m_previous{qgetenv(m_name.c_str())}
        {
            qputenv(m_name.c_str(), value.toUtf8());
        }

        EnvVarGuard(const EnvVarGuard&)            = delete;
        EnvVarGuard& operator=(const EnvVarGuard&) = delete;
        EnvVarGuard(EnvVarGuard&&)                 = delete;
        EnvVarGuard& operator=(EnvVarGuard&&)      = delete;

        ~EnvVarGuard()
        {
            if (m_hadPrevious) {
                qputenv(m_name.c_str(), m_previous);
            } else {
                qunsetenv(m_name.c_str());
            }
        }

    private:
        std::string m_name;
        bool m_hadPrevious;
        QByteArray m_previous;
    };

    // Qt's standard-paths test mode redirects CacheLocation (and friends)
    // under a sandbox so tests never touch the real user cache directory.
    // That sandbox is shared by all test processes of the user, so the guard
    // also gives the process an application name of its own: CacheLocation
    // ends in it, and tests ctest runs in parallel don't share a directory.
    class StandardPathsTestModeGuard
    {
    public:
        StandardPathsTestModeGuard()
            : m_previousApplicationName{QCoreApplication::applicationName()}
        {
            QStandardPaths::setTestModeEnabled(true);
            QCoreApplication::setApplicationName(
                QStringLiteral("aide_test_") +
                QUuid::createUuid().toString(QUuid::WithoutBraces));
        }

        StandardPathsTestModeGuard(const StandardPathsTestModeGuard&) = delete;
        StandardPathsTestModeGuard& operator=(
            const StandardPathsTestModeGuard&)                   = delete;
        StandardPathsTestModeGuard(StandardPathsTestModeGuard&&) = delete;
        StandardPathsTestModeGuard& operator=(StandardPathsTestModeGuard&&) =
            delete;

        ~StandardPathsTestModeGuard()
        {
            QCoreApplication::setApplicationName(m_previousApplicationName);
            QStandardPaths::setTestModeEnabled(false);
        }

    private:
        QString m_previousApplicationName;
    };

    // Sets the process-wide organization name for the guard's lifetime and
    // restores the previous one, even if a REQUIRE() aborts the test early.
    class OrganizationNameGuard
    {
    public:
        explicit OrganizationNameGuard(const QString& name)
            : m_previous{QCoreApplication::organizationName()}
        {
            QCoreApplication::setOrganizationName(name);
        }

        OrganizationNameGuard(const OrganizationNameGuard&)            = delete;
        OrganizationNameGuard& operator=(const OrganizationNameGuard&) = delete;
        OrganizationNameGuard(OrganizationNameGuard&&)                 = delete;
        OrganizationNameGuard& operator=(OrganizationNameGuard&&)      = delete;

        ~OrganizationNameGuard()
        {
            QCoreApplication::setOrganizationName(m_previous);
        }

    private:
        QString m_previous;
    };

    namespace detail
    {
        // Creates an empty regular file at targetPath itself, and returns
        // that file's path (or an empty string if targetPath already exists,
        // or the file couldn't be created). A later QDir::mkpath(targetPath)
        // call is then guaranteed to fail: a directory can never be created
        // where a file already sits, regardless of platform-specific
        // permission semantics - unlike removing the owner-write bit,
        // which is a POSIX concept that doesn't reliably stop directory
        // content creation on Windows (a folder's read-only attribute is
        // cosmetic there, not an access control restriction).
        //
        // Missing parent directories are created rather than blocked: other
        // test processes may share them, and would lose their own block when
        // this one is removed.
        inline QString blockPathWithFile(const QString& targetPath)
        {
            auto path = QDir::cleanPath(targetPath);
            if (path.isEmpty() || QFileInfo::exists(path)) { return {}; }
            if (!QDir().mkpath(QFileInfo(path).path())) { return {}; }
            QFile blocker(path);
            if (!blocker.open(QIODevice::WriteOnly)) { return {}; }
            blocker.close();
            return path;
        }
    } // namespace detail

    // Blocks a QStandardPaths location from ever being created for the
    // guard's lifetime, by placing an empty file exactly where Qt would
    // need to create a directory (see blockPathWithFile). Use this instead
    // of an env-var override to isolate CacheLocation in particular: an
    // overridden HOME is not reliable there since Windows resolves it via
    // SHGetKnownFolderPath (ignores env vars entirely) and macOS's
    // NSSearchPathForDirectoriesInDomains-based resolution silently skips
    // its own test-mode substitution once HOME no longer matches what
    // Foundation actually resolved. Create a StandardPathsTestModeGuard first,
    // so that the blocked CacheLocation belongs to this process alone.
    class BlockedStandardLocationGuard
    {
    public:
        explicit BlockedStandardLocationGuard(
            QStandardPaths::StandardLocation location)
            : m_blockerPath(detail::blockPathWithFile(
                  QStandardPaths::writableLocation(location)))
        {}

        BlockedStandardLocationGuard(const BlockedStandardLocationGuard&) =
            delete;
        BlockedStandardLocationGuard& operator=(
            const BlockedStandardLocationGuard&)                     = delete;
        BlockedStandardLocationGuard(BlockedStandardLocationGuard&&) = delete;
        BlockedStandardLocationGuard& operator=(
            BlockedStandardLocationGuard&&) = delete;

        ~BlockedStandardLocationGuard()
        {
            if (!m_blockerPath.isEmpty()) { QFile::remove(m_blockerPath); }
        }

    private:
        QString m_blockerPath;
    };
} // namespace aide::test

#endif // AIDE_STANDARD_PATHS_TEST_GUARDS_HPP
