#include <windows.h>

#include "debugger.hpp"

bool aide::crashhandler::isDebuggerAttached()
{
    return IsDebuggerPresent() != FALSE;
}
