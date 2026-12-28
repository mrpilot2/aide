#ifndef AIDE_SERVICE_ID_HPP
#define AIDE_SERVICE_ID_HPP

#include <concepts>

#include <string_view>

namespace aide
{
    /**
     * @brief Identifies a Service: the ID text and a version.
     *
     * A Service interface holds its own, e.g.
     * `static constexpr aide::ServiceId serviceId{"com.acme.cad-model", 1};`.
     * Services are matched by the ID text, so no C++ or Qt type information
     * has to agree between the libraries. The version must match exactly.
     *
     * The IDs of a Plugin's Services start with its Plugin ID; the client
     * chooses its own freely, but the prefix `aide.` is reserved.
     */
    struct ServiceId
    {
        /// @param idText must outlive every use; a string literal does.
        constexpr ServiceId(std::string_view idText, int versionNumber)
            : id{idText}
            , version{versionNumber}
        {}

        std::string_view id;
        int version;
    };

    /// A Service interface: one with a static ServiceId member serviceId.
    template <typename T>
    concept Service = requires {
        { T::serviceId } -> std::convertible_to<ServiceId>;
    };
} // namespace aide

#endif // AIDE_SERVICE_ID_HPP
