

#ifndef AIDE_MENU_CONTAINER_INTERFACE_HPP
#define AIDE_MENU_CONTAINER_INTERFACE_HPP

#include <memory>

#include <QObject>

#include <aide/aidecore_export.h>

class QMenu;

namespace aide
{
    class AIDECORE_EXPORT MenuContainerInterface : public QObject
    {
        Q_OBJECT
    public:
        MenuContainerInterface() = default;
        ~MenuContainerInterface() override;

        MenuContainerInterface(const MenuContainerInterface&) = delete;
        MenuContainerInterface& operator=(const MenuContainerInterface&) =
            delete;
        MenuContainerInterface(MenuContainerInterface&&)            = delete;
        MenuContainerInterface& operator=(MenuContainerInterface&&) = delete;

        /// The menu; nullptr once its parent widget has destroyed it.
        [[nodiscard]] virtual QMenu* menu() const = 0;
    };

    using MenuContainerInterfacePtr = std::unique_ptr<MenuContainerInterface>;
} // namespace aide

#endif // AIDE_MENU_CONTAINER_INTERFACE_HPP
