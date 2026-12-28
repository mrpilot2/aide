#include <array>
#include <unistd.h>

#include <sys/proc.h>
#include <sys/sysctl.h>

#include "debugger.hpp"

bool aide::crashhandler::isDebuggerAttached()
{
    std::array<int, 4> query{CTL_KERN, KERN_PROC, KERN_PROC_PID, getpid()};
    kinfo_proc info{};
    auto size = sizeof(info);
    if (sysctl(query.data(), static_cast<u_int>(query.size()), &info, &size,
               nullptr, 0) != 0) {
        return false;
    }
    return (info.kp_proc.p_flag & P_TRACED) != 0;
}
