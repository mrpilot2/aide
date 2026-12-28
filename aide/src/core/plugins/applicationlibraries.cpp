#include "applicationlibraries.hpp"

#include <QRegularExpression>

QStringList aide::core::applicationLibrariesIn(const QStringList& fileNames)
{
    // With an optional debug suffix, and the version before or after the file
    // extension. Qt's frameworks on macOS have no "6" in their names.
    // aide_install_plugin() refuses the same libraries, so change them there
    // too.
    static const QRegularExpression names{
        QStringLiteral(R"(^(?:lib)?(?:Qt6[A-Z][A-Za-z0-9]*|spdlog|fmt|)"
                       R"(Aide(?:BuildInformation|Core|Gui|Logger|Utils|)"
                       R"(Qt6Application|Qt6Widgets))(?:_?d|_debug)?)"
                       R"((?:\.[0-9]+)*\.(?:dll|dylib|so(?:\.[0-9]+)*)$)"
                       R"(|^Qt[A-Z][A-Za-z0-9]*\.framework$)")};
    return fileNames.filter(names);
}
