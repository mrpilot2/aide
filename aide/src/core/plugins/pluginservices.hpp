#ifndef AIDE_PLUGIN_SERVICES_HPP
#define AIDE_PLUGIN_SERVICES_HPP

#include <functional>
#include <set>
#include <string>

#include <aide/serviceid.hpp>
#include <aide/servicesinterface.hpp>

namespace aide::core
{
    class ContributionGate;
    class ServiceRegistry;

    /// Finds Services for a Plugin, and publishes and withdraws its own.
    class PluginServices : public ServicesInterface
    {
    public:
        /// @param gate and @p registry must outlive this object.
        /// @param dependencies the Plugin IDs of the running dependencies,
        /// whose Services the Plugin may find.
        PluginServices(const ContributionGate& gate, ServiceRegistry& registry,
                       std::set<std::string, std::less<>> dependencies);

        /// Refuses the Plugin's Services from now on; called when its start()
        /// returned.
        void endStart();

        /// Withdraws the Plugin's Services. Close the gate before.
        void removeAll();

    protected:
        bool publishService(const ServiceId& id, void* service) override;

        void* findService(const ServiceId& id) override;

    private:
        const ContributionGate& m_gate;
        ServiceRegistry& m_registry;
        std::set<std::string, std::less<>> m_dependencies;
        bool m_starting{true};
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_SERVICES_HPP
