#include "closecheckregistry.hpp"

#include <algorithm>
#include <cstdint>
#include <exception>
#include <memory>
#include <string>
#include <utility>

using aide::CloseCheckAnswer;
using aide::CloseCheckHandle;
using aide::core::CloseCheckRegistry;

namespace
{
    // Who registered the Close Check, for the log.
    template <typename Entry>
    std::string ownerOf(const Entry& entry)
    {
        if (entry.pluginId == nullptr) { return {}; }
        return std::string{" of plugin "} + entry.pluginId;
    }
} // namespace

CloseCheckRegistry::CloseCheckRegistry(LoggerPtr logger)
    : m_logger{std::move(logger)}
{}

CloseCheckHandle CloseCheckRegistry::registerCloseCheck(CloseCheck check)
{
    return registerCloseCheck(std::move(check), 0, nullptr);
}

CloseCheckHandle CloseCheckRegistry::registerCloseCheck(
    CloseCheck check, std::uint64_t precedence, const char* pluginId)
{
    if (!check) {
        m_logger->warn("An empty Close Check was not registered");
        return {};
    }

    const CloseCheckHandle handle{m_nextHandle++};
    // The entries are sorted by descending precedence.
    const auto position =
        std::ranges::find_if(m_entries, [precedence](const Entry& entry) {
            return entry.precedence < precedence;
        });
    m_entries.insert(
        position,
        {.handle     = handle,
         .precedence = precedence,
         .pluginId   = pluginId,
         .check      = std::make_shared<const CloseCheck>(std::move(check))});
    return handle;
}

bool CloseCheckRegistry::unregisterCloseCheck(CloseCheckHandle handle)
{
    if (std::erase_if(m_entries, [&handle](const Entry& entry) {
            return entry.handle == handle;
        }) == 0) {
        m_logger->warn("There is no Close Check with handle {} to unregister",
                       handle.value);
        return false;
    }
    return true;
}

bool CloseCheckRegistry::runCloseChecks() const
{
    // A copy, because a check may register and unregister Close Checks, also
    // itself, while it runs.
    const auto entries = m_entries;

    return std::ranges::all_of(entries, [this](const Entry& entry) {
        return !isRegistered(entry.handle) ||
               ask(entry) == CloseCheckAnswer::GoOn;
    });
}

bool CloseCheckRegistry::isRegistered(CloseCheckHandle handle) const
{
    return std::ranges::find(m_entries, handle, &Entry::handle) !=
           m_entries.cend();
}

CloseCheckAnswer CloseCheckRegistry::ask(const Entry& entry) const
{
    try {
        return (*entry.check)();
    }
    catch (const std::exception& e) {
        m_logger->error(
            "Close Check {}{} threw an exception and counts as \"go on\": {}",
            entry.handle.value, ownerOf(entry), e.what());
    }
    catch (...) {
        m_logger->error(
            "Close Check {}{} threw an unknown exception and counts as \"go "
            "on\"",
            entry.handle.value, ownerOf(entry));
    }
    return CloseCheckAnswer::GoOn;
}
