#ifndef AIDE_TEST_GREETING_SERVICE_HPP
#define AIDE_TEST_GREETING_SERVICE_HPP

#include <QString>

#include <aide/serviceid.hpp>

namespace aidetest
{
    /// A Service header, as a client application ships it in its Plugin SDK.
    class GreetingService
    {
    public:
        static constexpr aide::ServiceId serviceId{
            "org.aide.test-application.greeting", 1};

        virtual ~GreetingService() = default;

        virtual void greet(const QString& name) = 0;
    };
} // namespace aidetest

#endif // AIDE_TEST_GREETING_SERVICE_HPP
