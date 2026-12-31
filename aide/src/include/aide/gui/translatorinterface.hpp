#ifndef AIDE_TRANSLATORINTERFACE_HPP
#define AIDE_TRANSLATORINTERFACE_HPP

#include <set>
#include <string>

class QDir;
class QString;

namespace aide::gui
{
    class TranslatorInterface
    {
    public:
        virtual ~TranslatorInterface() = default;

        virtual void addAdditionalTranslationFilePath(
            const QDir& path, const QString& fileName) = 0;

        /// Installs the translations @p fileName_<language>.qm in @p path for
        /// the application's language, like
        /// addAdditionalTranslationFilePath(), but doesn't offer their
        /// languages in getAvailableTranslations(). Only the UI languages
        /// before the first English one count, because aIDE's own texts are
        /// English. Nothing happens if there are none for them.
        virtual void installTranslations(const QDir& path,
                                         const QString& fileName) = 0;

        /// Removes the translations installed for @p path and @p fileName,
        /// by either function, and their languages from
        /// getAvailableTranslations(). Nothing happens if there are none.
        virtual void removeTranslations(const QDir& path,
                                        const QString& fileName) = 0;

        [[nodiscard]] virtual std::set<std::string> getAvailableTranslations()
            const = 0;
    };
} // namespace aide::gui

#endif // AIDE_TRANSLATORINTERFACE_HPP
