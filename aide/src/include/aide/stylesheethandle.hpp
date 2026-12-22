#ifndef AIDE_STYLE_SHEET_HANDLE_HPP
#define AIDE_STYLE_SHEET_HANDLE_HPP

#include <QtGlobal>

namespace aide
{
    /**
     * @brief Identifies one style sheet added with
     * AppearanceManager::addStyleSheet(), to remove it again with
     * AppearanceManager::removeStyleSheet().
     *
     * A default-constructed handle identifies no style sheet.
     */
    struct StyleSheetHandle
    {
        quint64 value{};

        bool operator==(const StyleSheetHandle& rhs) const = default;
    };
} // namespace aide

#endif // AIDE_STYLE_SHEET_HANDLE_HPP
