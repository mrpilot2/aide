#include "toolwindowappearance.hpp"

#include <array>

#include <aide/hierarchicalid.hpp>
#include <aide/settingsinterface.hpp>

#include "toolwindowview.hpp"

using aide::HierarchicalId;
using aide::core::ToolWindowAppearance;
using aide::core::ToolWindowAppearanceSettings;

namespace
{
    // Appearance/ToolWindows/<option> in the versionable settings.
    HierarchicalId key(const char* option)
    {
        return HierarchicalId("Appearance")("ToolWindows")(option);
    }

    struct Option
    {
        const char* name;
        bool ToolWindowAppearance::* flag;
    };

    constexpr auto OPTIONS = std::to_array<Option>({
        {.name = "ShowBars", .flag = &ToolWindowAppearance::showBars},
        {.name = "ShowNames", .flag = &ToolWindowAppearance::showNames},
        {.name = "SideBySideLeft",
         .flag = &ToolWindowAppearance::sideBySideLeft},
        {.name = "SideBySideRight",
         .flag = &ToolWindowAppearance::sideBySideRight},
        {.name = "Widescreen", .flag = &ToolWindowAppearance::widescreen},
        {.name = "RememberSizePerToolWindow",
         .flag = &ToolWindowAppearance::sizePerToolWindow},
    });

    ToolWindowAppearance load(aide::SettingsInterface& settings)
    {
        ToolWindowAppearance appearance;
        for (const auto& option : OPTIONS) {
            appearance.*option.flag =
                settings.value(key(option.name), appearance.*option.flag)
                    .toBool();
        }
        return appearance;
    }
} // namespace

ToolWindowAppearanceSettings::ToolWindowAppearanceSettings(
    ToolWindowView& view, SettingsInterface& settings)
    : m_view{view}
    , m_settings{settings}
    , m_current{load(settings)}
{
    m_view.setAppearance(m_current);
}

const ToolWindowAppearance& ToolWindowAppearanceSettings::current() const
{
    return m_current;
}

void ToolWindowAppearanceSettings::apply(const ToolWindowAppearance& appearance)
{
    for (const auto& option : OPTIONS) {
        m_settings.setValue(key(option.name), appearance.*option.flag);
    }
    m_current = appearance;
    m_view.setAppearance(m_current);
}
