# Crashes are captured by Sentry's Crashpad fork and reported locally

A crashed process can't reliably show a dialog or walk its own stack, so aIDE captures a Crash from outside, with Sentry's fork of Crashpad (Conan package `sentry-crashpad`). Its handler starts aIDE's own Crash Reporter, a separate executable that shows a readable stack trace at once. Nothing is uploaded: the user files the Crash Report in the browser, through a URL template that the client application sets for its issue tracker.

Crashpad itself only writes minidumps. The text comes from the fork's experimental `CRASHPAD_ENABLE_STACKTRACE` option, which walks the stack on the user's machine and stores the result in the minidump. The Conan Center recipe doesn't offer that option, so aIDE carries its own recipe, with fixes on top.

## Considered Options

- **Own signal and exception handlers plus a stack-trace library**: no minidump and fewer dependencies, but the capture code would be ours to maintain on three platforms, and on macOS it would be best effort only.
- **Upstream Crashpad**: we found no hook to start a reporter, and it leaves turning a minidump into text to other tools. Its Conan recipe dates from 2022 and failed to build with GCC 15 and Clang 21.
- **`sentry-crashpad` with rust-minidump for the text**: adds 11–15 MB per platform, and showed a single frame for a stack overflow on the main thread. It remains the fallback for a platform on which the stack-trace option doesn't work.
- **Showing the report only at the next start**: simpler, but the user sees the application vanish without explanation. It is kept for the case that the Crash Reporter could not start.

## Consequences

- The approach has only been tried on Linux x86_64. The first implementation step is a thin end-to-end version on Linux, Windows and macOS.
- The crash handler is an optional build component, and off by default for clients that build it in. Clients ship two more executables, Crashpad's handler and the Crash Reporter.
- A minidump holds raw memory, so possibly private data. It is deleted with the Crash Report unless the client chooses to keep minidumps.
- The Crash Reporter can't call client code. What a client contributes, such as its issue tracker or extra details, is data set before the Crash.
- Functions that a stripped binary doesn't export appear without a name; every frame has its library, offset and build ID, so developers can look them up with their own symbols.
- Windows fast-fail crashes are not caught. Crashpad needs a DLL registered in the Windows registry for them, which is up to the client's installer.
