#ifndef AIDE_SERVICES_INTERFACE_HPP
#define AIDE_SERVICES_INTERFACE_HPP

#include <aide/serviceid.hpp>
#include <aide/servicepublisherinterface.hpp>

namespace aide
{
    /**
     * @brief The Services a Plugin finds and publishes, see
     * PluginContext::services(). GUI thread only.
     *
     * What find() returns in start() stays valid until the Plugin's stop()
     * returns. The client publishes its Services before
     * Application::startPlugins(); a Plugin publishes its own during its
     * start() only, under IDs that start with its Plugin ID. aIDE withdraws
     * them after the Plugin's stop() or a failed start(), before it destroys
     * the Plugin object.
     */
    class ServicesInterface : public ServicePublisherInterface
    {
    public:
        /**
         * @brief The Service T, published under T::serviceId with exactly
         * its version.
         * @return nullptr, logging the Service ID and the reason, if there
         *         is none; the Plugin decides whether to fail start() then.
         */
        template <Service T>
        [[nodiscard]] T* find()
        {
            return static_cast<T*>(findService(T::serviceId));
        }

    protected:
        /// The pointer that was published under @p id, or nullptr.
        virtual void* findService(const ServiceId& id) = 0;
    };
} // namespace aide

#endif // AIDE_SERVICES_INTERFACE_HPP
