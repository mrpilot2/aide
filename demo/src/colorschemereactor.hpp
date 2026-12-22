#ifndef DEMO_COLOR_SCHEME_REACTOR_HPP
#define DEMO_COLOR_SCHEME_REACTOR_HPP

#include <QObject>
#include <QString>

#include <aide/appearancemanager.hpp>
#include <aide/colorscheme.hpp>

namespace demo
{
    inline QString iconPathForScheme(aide::ColorScheme scheme)
    {
        return scheme == aide::ColorScheme::Light ? ":/demo/icons/dark"
                                                  : ":/demo/icons/light";
    }

    /**
     * @brief Updates the demo's System-theme icon search path when the OS
     * color scheme changes.
     */
    class ColorSchemeReactor : public QObject
    {
        Q_OBJECT
    public:
        explicit ColorSchemeReactor(aide::AppearanceManager& manager,
                                    QObject* parent = nullptr)
            : QObject(parent)
            , m_manager(manager)
        {}

    public slots:
        void onColorSchemeChanged(aide::ColorScheme scheme)
        {
            m_manager.addIconSearchPath("System", iconPathForScheme(scheme));
        }

    private:
        aide::AppearanceManager& m_manager;
    };
} // namespace demo

#endif // DEMO_COLOR_SCHEME_REACTOR_HPP
