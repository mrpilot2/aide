#ifndef AIDE_CRASH_HANDLER_HPP
#define AIDE_CRASH_HANDLER_HPP

namespace aide::crashhandler
{
    /**
     * @brief From now on, a Crash of this process starts the Crash Reporter.
     *
     * Needs a QCoreApplication. Does nothing but log the reason when a debugger
     * is attached, in a sanitizer build, when the environment variable
     * AIDE_DISABLE_CRASH_HANDLER is 1, or when something it needs is missing.
     */
    void start();
} // namespace aide::crashhandler

#endif // AIDE_CRASH_HANDLER_HPP
