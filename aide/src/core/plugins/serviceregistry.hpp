#ifndef AIDE_SERVICE_REGISTRY_HPP
#define AIDE_SERVICE_REGISTRY_HPP

#include <functional>
#include <map>
#include <set>
#include <string>

#include <aide/aidecore_export.h>
#include <aide/loggerinterface.hpp>
#include <aide/serviceid.hpp>
#include <aide/servicepublisherinterface.hpp>
#include <string_view>

class QThread;

namespace aide::core
{
    /// The Plugin IDs of the dependencies whose Services a Plugin may find.
    using DependencyIds = std::set<std::string, std::less<>>;

    /**
     * @brief The published Services of the client and the Plugins. Used on
     * the GUI thread only, the thread it was created on.
     *
     * As a ServicePublisherInterface it is the client's: it refuses IDs with
     * the reserved prefix `aide.`, and everything after
     * closeClientPublishing().
     */
    class AIDECORE_EXPORT ServiceRegistry : public ServicePublisherInterface
    {
    public:
        explicit ServiceRegistry(LoggerPtr logger);

        /// Refuses the client's Services from now on; called when the Plugins
        /// start.
        void closeClientPublishing();

        /// Publishes a Service of the Plugin @p provider, which checked the
        /// ID. Refused only if the ID and version are taken.
        [[nodiscard]] bool publishForPlugin(const ServiceId& id, void* service,
                                            std::string_view provider);

        /// The Service with the ID and version; else nullptr, logging why the
        /// Plugin @p requester gets none.
        /// @param dependencies the Plugin IDs of the running dependencies of
        /// @p requester, whose Services it may use besides the client's and
        /// its own.
        [[nodiscard]] void* find(const ServiceId& id,
                                 std::string_view requester,
                                 const DependencyIds& dependencies) const;

        [[nodiscard]] bool isPublished(const ServiceId& id) const;

        /// Withdraws the Services of the Plugin @p provider.
        void withdraw(std::string_view provider);

    protected:
        bool publishService(const ServiceId& id, void* service) override;

    private:
        struct Key
        {
            std::string id;
            int version{};

            auto operator<=>(const Key&) const = default;
        };

        struct Published
        {
            void* service{nullptr};
            // Empty for the client.
            std::string provider;
        };

        [[nodiscard]] static Key keyOf(const ServiceId& id);

        [[nodiscard]] bool add(const ServiceId& id, void* service,
                               std::string_view provider);

        LoggerPtr m_logger;
        const QThread* m_guiThread;
        bool m_clientMayPublish{true};
        std::map<Key, Published> m_services;
    };
} // namespace aide::core

#endif // AIDE_SERVICE_REGISTRY_HPP
