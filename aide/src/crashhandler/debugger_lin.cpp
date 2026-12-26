#include <fstream>
#include <string>

#include "debugger.hpp"

bool aide::crashhandler::isDebuggerAttached()
{
    std::ifstream status{"/proc/self/status"};
    for (std::string key; status >> key;) {
        if (key == "TracerPid:") {
            int tracer{0};
            status >> tracer;
            return tracer != 0;
        }
    }
    return false;
}
