#include <stdexcept>

#include <aide/coreapplication.hpp>
#include <aide/logger/loggerfactory.hpp>

using aide::CoreApplication;
using aide::LoggerPtr;

namespace
{
    // Runs before QCoreApplication is constructed: its applicationName()
    // falls back to the executable's name from then on.
    int& requireNames(int& argc)
    {
        if (QCoreApplication::organizationName().isEmpty() ||
            QCoreApplication::applicationName().isEmpty()) {
            throw std::runtime_error(
                "Application name and organization name need to be set before "
                "creating an aide::CoreApplication. This ensures that the "
                "logger uses a meaningful file path.");
        }
        return argc;
    }
} // namespace

// NOLINTNEXTLINE
CoreApplication::CoreApplication(int& argc, char* argv[])
    : QCoreApplication(requireNames(argc), argv)
{
    core::LoggerFactory::disableLoggingToConsole();
}

LoggerPtr CoreApplication::logger()
{
    return logger(QCoreApplication::applicationName().toStdString());
}

LoggerPtr CoreApplication::logger(const std::string& loggerName)
{
    return core::LoggerFactory::createLogger(loggerName);
}

void CoreApplication::enableLoggingToConsole()
{
    core::LoggerFactory::enableLoggingToConsole();
}

void CoreApplication::disableLoggingToConsole()
{
    core::LoggerFactory::disableLoggingToConsole();
}
