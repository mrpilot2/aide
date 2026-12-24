#ifndef AIDE_TEST_GREETING_SERVICE_HPP
#define AIDE_TEST_GREETING_SERVICE_HPP

#include <QString>

namespace aidetest
{
    /// A Service header, as a client application ships it in its Plugin SDK.
    class GreetingService
    {
    public:
        virtual ~GreetingService() = default;

        virtual void greet(const QString& name) = 0;
    };
} // namespace aidetest

#endif // AIDE_TEST_GREETING_SERVICE_HPP
