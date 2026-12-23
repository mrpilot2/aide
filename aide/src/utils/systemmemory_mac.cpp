
#include <array>

#include <sys/sysctl.h>

#include <aide/utils/systemmemory.hpp>

using aide::utils::SystemMemory;

std::optional<uint64_t> SystemMemory::getAvailableRAMInBytes()
{
    std::array mib{CTL_HW, HW_MEMSIZE};
    uint64_t value = 0;
    size_t length  = sizeof(value);

    if (-1 == sysctl(mib.data(), static_cast<u_int>(mib.size()), &value,
                     &length, nullptr, 0)) {
        return std::nullopt;
    }
    return value;
}
