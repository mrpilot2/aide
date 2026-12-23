

#ifndef AIDE_MENU_CONTAINER_HPP
#define AIDE_MENU_CONTAINER_HPP

#include <QMenu>
#include <QPointer>

#include <aide/menucontainerinterface.hpp>

class QWidget;

namespace aide
{
    class MenuContainer : public MenuContainerInterface
    {
        Q_OBJECT
    public:
        explicit MenuContainer(QWidget* parent = nullptr);

        ~MenuContainer() override;

        MenuContainer(const MenuContainer&)            = delete;
        MenuContainer& operator=(const MenuContainer&) = delete;
        MenuContainer(MenuContainer&&)                 = delete;
        MenuContainer& operator=(MenuContainer&&)      = delete;

        [[nodiscard]] QMenu* menu() const override;

    private:
        // Belongs to its parent widget, which may destroy it first.
        QPointer<QMenu> m_menu;
    };
} // namespace aide

#endif // AIDE_MENU_CONTAINER_HPP
