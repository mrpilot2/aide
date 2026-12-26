// A small aIDE application for crashhandlertest.cpp, which starts it as a
// process of its own.
//
//   crashingapplication [--crash] [--traced]
//     --crash   crash through a null pointer, several calls deep; without it
//               the application ends normally right after starting
//     --traced  run as if in a debugger

#include <csignal>
#include <cstdlib>
#include <span>
#include <unistd.h>

#include <sys/prctl.h>
#include <sys/ptrace.h>
#include <sys/wait.h>

#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <string_view>

namespace
{
    // Never inlined, so that each function has a frame of its own. The addition
    // after each call keeps the compiler from turning the call into a jump.
    [[gnu::noinline]] int readPageCount(const volatile int* pageCount)
    {
        // The Crash
        // cppcheck-suppress [nullPointer,ctunullpointer]
        return *pageCount + 1;
    }

    [[gnu::noinline]] int openDocument(const volatile int* pageCount)
    {
        return readPageCount(pageCount) + 1;
    }

    [[gnu::noinline]] int restoreSession(const volatile int* pageCount)
    {
        return openDocument(pageCount) + 1;
    }

    // Returns in a child process that this process traces, as a debugger does.
    void continueTraced()
    {
        const auto child = fork();
        if (child == 0) {
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg)
            ptrace(PTRACE_TRACEME, 0, nullptr, nullptr);
            return;
        }

        int status{0};
        while (waitpid(child, &status, 0) == child && WIFSTOPPED(status)) {
            const auto signal = static_cast<long>(WSTOPSIG(status));
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg)
            ptrace(PTRACE_CONT, child, nullptr, signal);
        }
        _exit(WIFEXITED(status) ? WEXITSTATUS(status) : EXIT_FAILURE);
    }
} // namespace

int main(int argc, char* argv[])
{
    bool crash{false};
    for (const std::string_view argument :
         std::span(argv, static_cast<std::size_t>(argc)).subspan(1)) {
        if (argument == "--crash") { crash = true; }
        if (argument == "--traced") { continueTraced(); }
    }

    aide::Application::setOrganizationName("aide_test");
    aide::Application::setApplicationName("crashingapplication");

    aide::ApplicationConfig config;
    config.setEnabled(aide::ApplicationConfig::Feature::CrashHandler, true);
    const aide::Application application(argc, argv, config);

    return crash ? restoreSession(nullptr) : EXIT_SUCCESS;
}
