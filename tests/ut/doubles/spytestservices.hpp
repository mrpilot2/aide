#ifndef AIDE_SPY_TEST_SERVICES_HPP
#define AIDE_SPY_TEST_SERVICES_HPP

#include <QString>
#include <QStringList>

#include <aide/registration.hpp>
#include <aidetest/greetingservice.hpp>
#include <aidetest/newsservice.hpp>

namespace aide::test
{
    /// The test application's greeting Service, recording whom the plugins
    /// greeted. Needs the test Plugin SDK.
    class SpyGreetingService : public aidetest::GreetingService
    {
    public:
        void greet(const QString& name) override { greeted.append(name); }

        QStringList greeted;
    };

    /// The test application's news Service, recording the readers the
    /// plugins added and haven't let go of yet. Needs the test Plugin SDK.
    class SpyNewsService : public aidetest::NewsService
    {
    public:
        aide::Registration addReader(const QString& name) override
        {
            readers.append(name);
            return aide::Registration{[this, name] {
                readers.removeOne(name);
            }};
        }

        QStringList readers;
    };
} // namespace aide::test

#endif // AIDE_SPY_TEST_SERVICES_HPP
