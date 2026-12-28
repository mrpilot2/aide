#include "pluginappearance.hpp"

#include <algorithm>
#include <format>
#include <utility>

#include <aide/appearancebatch.hpp>
#include <aide/appearancemanager.hpp>

#include "contributiongate.hpp"

using aide::ColorScheme;
using aide::StyleSheetHandle;
using aide::Theme;
using aide::core::PluginAppearance;

PluginAppearance::PluginAppearance(const ContributionGate& gate,
                                   AppearanceManager& manager)
    : m_gate{gate}
    , m_manager{manager}
{}

void PluginAppearance::removeAll()
{
    const AppearanceBatch batch{m_manager};
    // Style sheets first: they may use the tokens.
    for (const auto handle : std::exchange(m_styleSheets, {})) {
        m_manager.removeStyleSheet(handle);
    }
    for (const auto& name : std::exchange(m_themes, {})) {
        m_manager.removeTheme(name);
    }
    for (const auto& name : std::exchange(m_tokens, {})) {
        m_manager.removeToken(name);
    }
}

bool PluginAppearance::registerTheme(Theme theme)
{
    if (!m_gate.canContribute()) { return false; }
    const auto name = theme.name;
    if (!m_manager.registerTheme(std::move(theme))) {
        m_gate.refuse(std::format(R"(the Theme name "{}" is in use)",
                                  name.toStdString()));
        return false;
    }
    m_themes.append(name);
    return true;
}

bool PluginAppearance::removeTheme(const QString& name)
{
    if (!m_gate.canRemove()) { return false; }
    if (!m_themes.removeOne(name)) {
        m_gate.refuse(std::format(R"(it didn't register the Theme "{}")",
                                  name.toStdString()));
        return false;
    }
    return m_manager.removeTheme(name);
}

bool PluginAppearance::defineToken(const QString& name,
                                   const QColor& lightValue,
                                   const QColor& darkValue)
{
    if (!m_gate.canContribute()) { return false; }
    if (!m_manager.defineToken(name, lightValue, darkValue)) {
        m_gate.refuse(std::format(R"(the token name "{}" is in use)",
                                  name.toStdString()));
        return false;
    }
    m_tokens.append(name);
    return true;
}

bool PluginAppearance::removeToken(const QString& name)
{
    if (!m_gate.canRemove()) { return false; }
    if (!m_tokens.removeOne(name)) {
        m_gate.refuse(std::format(R"(it didn't define the Client Token "{}")",
                                  name.toStdString()));
        return false;
    }
    return m_manager.removeToken(name);
}

StyleSheetHandle PluginAppearance::addStyleSheet(const QString& qss)
{
    if (!m_gate.canContribute()) { return {}; }
    const auto handle = m_manager.addStyleSheet(qss);
    m_styleSheets.push_back(handle);
    return handle;
}

bool PluginAppearance::removeStyleSheet(StyleSheetHandle handle)
{
    if (!m_gate.canRemove()) { return false; }
    if (std::erase(m_styleSheets, handle) == 0) {
        m_gate.refuse(
            std::format("it didn't add the style sheet {}", handle.value));
        return false;
    }
    return m_manager.removeStyleSheet(handle);
}

QStringList PluginAppearance::themeNames() const
{
    if (!m_gate.isOnGuiThread()) { return {}; }
    return m_manager.themeNames();
}

QString PluginAppearance::activeThemeName() const
{
    if (!m_gate.isOnGuiThread()) { return {}; }
    return m_manager.activeThemeName();
}

ColorScheme PluginAppearance::colorScheme() const
{
    if (!m_gate.isOnGuiThread()) { return ColorScheme::Light; }
    return m_manager.colorScheme();
}

QColor PluginAppearance::color(const QString& tokenName) const
{
    if (!m_gate.isOnGuiThread()) { return {}; }
    return m_manager.color(tokenName);
}

int PluginAppearance::metric(const QString& tokenName) const
{
    if (!m_gate.isOnGuiThread()) { return 0; }
    return m_manager.metric(tokenName);
}
