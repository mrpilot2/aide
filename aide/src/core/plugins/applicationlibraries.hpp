#ifndef AIDE_APPLICATION_LIBRARIES_HPP
#define AIDE_APPLICATION_LIBRARIES_HPP

#include <QStringList>

namespace aide::core
{
    /**
     * @brief Those of @p fileNames that name a library of Qt, aIDE, spdlog or
     * fmt, on any platform. A plugin uses the application's copies of them and
     * must not bring its own.
     */
    [[nodiscard]] QStringList applicationLibrariesIn(
        const QStringList& fileNames);
} // namespace aide::core

#endif // AIDE_APPLICATION_LIBRARIES_HPP
