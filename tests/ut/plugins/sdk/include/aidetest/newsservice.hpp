#ifndef AIDE_TEST_NEWS_SERVICE_HPP
#define AIDE_TEST_NEWS_SERVICE_HPP

#include <QObject>
#include <QString>
#include <QtGlobal>

#include <aide/registration.hpp>
#include <aide/serviceid.hpp>

#ifdef AIDE_TEST_SERVICE_LIBRARY
#define AIDE_TEST_SERVICE_EXPORT Q_DECL_EXPORT
#else
#define AIDE_TEST_SERVICE_EXPORT Q_DECL_IMPORT
#endif

namespace aidetest
{
    /// A Service with a signal, in a shared library of the application's
    /// Services, which its moc code needs.
    class AIDE_TEST_SERVICE_EXPORT NewsService : public QObject
    {
        Q_OBJECT

    public:
        static constexpr aide::ServiceId serviceId{
            "org.aide.test-application.news", 1};

        using QObject::QObject;

        /// Adds a reader, until the result is destroyed.
        [[nodiscard]] virtual aide::Registration addReader(
            const QString& name) = 0;

    signals:
        void published(const QString& headline);
    };
} // namespace aidetest

#endif // AIDE_TEST_NEWS_SERVICE_HPP
