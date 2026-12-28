#ifndef AIDE_SERVICE_PUBLISHER_INTERFACE_HPP
#define AIDE_SERVICE_PUBLISHER_INTERFACE_HPP

#include <memory>

#include <aide/serviceid.hpp>
#include <type_traits>

namespace aide
{
    /**
     * @brief Publishes Services, the interfaces that Plugins look up by type
     * with ServicesInterface::find(). GUI thread only.
     *
     * The provider owns the object; aIDE only keeps a pointer to it. Each
     * Service ID and version has one provider; one provider may publish
     * several versions of a Service side by side. Nobody withdraws a Service
     * by hand, so there are no notifications about Services that come and
     * go: what changes, such as the open document, belongs into the Service.
     */
    class ServicePublisherInterface
    {
    public:
        virtual ~ServicePublisherInterface() = default;

        /**
         * @brief Publishes @p service under T::serviceId.
         *
         * Name the interface: `publish<CadModelInterface>(model)`.
         * @return false, publishing nothing and logging an error, if the
         *         Service ID and version are already published, or the rules
         *         of the publisher refuse it.
         */
        template <Service T>
        // Providers whose Services can't clash may ignore the result.
        // NOLINTNEXTLINE(modernize-use-nodiscard)
        bool publish(std::type_identity_t<T>& service)
        {
            return publishService(T::serviceId,
                                  static_cast<void*>(std::addressof(service)));
        }

    protected:
        /// Publishes @p service, a pointer to the interface @p id names.
        virtual bool publishService(const ServiceId& id, void* service) = 0;
    };
} // namespace aide

#endif // AIDE_SERVICE_PUBLISHER_INTERFACE_HPP
