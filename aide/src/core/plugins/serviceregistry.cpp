#include "serviceregistry.hpp"

#include <format>
#include <string>
#include <utility>

#include <QThread>

using aide::ServiceId;
using aide::core::ServiceRegistry;

namespace
{
    constexpr std::string_view RESERVED_PREFIX{"aide."};

    std::string providerName(std::string_view provider)
    {
        return provider.empty() ? std::string{"the client"}
                                : std::format("plugin {}", provider);
    }
} // namespace

ServiceRegistry::ServiceRegistry(LoggerPtr logger)
    : m_logger{std::move(logger)}
    , m_guiThread{QThread::currentThread()}
{}

void ServiceRegistry::closeClientPublishing()
{
    m_clientMayPublish = false;
}

bool ServiceRegistry::publishForPlugin(const ServiceId& id, void* service,
                                       std::string_view provider)
{
    return add(id, service, provider);
}

void* ServiceRegistry::find(const ServiceId& id, std::string_view requester,
                            const DependencyIds& dependencies) const
{
    const auto found = m_services.find(keyOf(id));
    if (found != m_services.end()) {
        const auto& provider = found->second.provider;
        if (provider.empty() || provider == requester ||
            dependencies.contains(provider)) {
            return found->second.service;
        }
        m_logger->warn(
            "Plugin {} found no Service {} version {}: plugin {} publishes it, "
            "which isn't among its running dependencies in their version "
            "range; if it doesn't declare one, declare a dependency on {} in "
            "its plugin.json",
            requester, id.id, id.version, provider, provider);
        return nullptr;
    }

    std::string versions;
    for (const auto& [key, published] : m_services) {
        if (key.id != id.id) { continue; }
        versions +=
            (versions.empty() ? "" : ", ") + std::to_string(key.version);
    }
    const auto reason =
        versions.empty()
            ? std::string{"none is published under this ID"}
            : std::format("only version {} is published", versions);
    m_logger->warn("Plugin {} found no Service {} version {}: {}", requester,
                   id.id, id.version, reason);
    return nullptr;
}

bool ServiceRegistry::isPublished(const ServiceId& id) const
{
    return m_services.contains(keyOf(id));
}

void ServiceRegistry::withdraw(std::string_view provider)
{
    std::erase_if(m_services, [provider](const auto& entry) {
        return entry.second.provider == provider;
    });
}

bool ServiceRegistry::publishService(const ServiceId& id, void* service)
{
    const auto refuse = [&](std::string_view why) {
        m_logger->error("Refusing the client's Service {} version {}: {}",
                        id.id, id.version, why);
        return false;
    };
    if (QThread::currentThread() != m_guiThread) {
        return refuse("Services are published on the GUI thread only");
    }
    if (!m_clientMayPublish) {
        return refuse(
            "the client publishes its Services before "
            "Application::startPlugins()");
    }
    if (id.id.starts_with(RESERVED_PREFIX)) {
        return refuse("the prefix aide. is reserved");
    }
    return add(id, service, {});
}

ServiceRegistry::Key ServiceRegistry::keyOf(const ServiceId& id)
{
    return Key{.id = std::string{id.id}, .version = id.version};
}

bool ServiceRegistry::add(const ServiceId& id, void* service,
                          std::string_view provider)
{
    if (id.id.empty() || service == nullptr) {
        m_logger->error("Refusing a Service of {}: {}", providerName(provider),
                        id.id.empty() ? "its ID is empty" : "it is null");
        return false;
    }
    const auto [where, added] = m_services.try_emplace(
        keyOf(id),
        Published{.service = service, .provider = std::string{provider}});
    if (!added) {
        m_logger->error(
            "Refusing Service {} version {} of {}: {} already published it",
            id.id, id.version, providerName(provider),
            providerName(where->second.provider));
    }
    return added;
}
