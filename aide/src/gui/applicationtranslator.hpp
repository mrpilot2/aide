#ifndef AIDE_APPLICATIONTRANSLATOR_HPP
#define AIDE_APPLICATIONTRANSLATOR_HPP

#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>

#include <QString>
#include <QStringList>
#include <QTranslator>

#include <aide/gui/translatorinterface.hpp>
#include <aide/loggerinterface.hpp>

class QDir;

namespace aide::gui
{
    /// The UI languages, e.g. of QLocale().uiLanguages(), before the first
    /// English one. aIDE ships English texts, so its own lookup ends there;
    /// installTranslations() looks for the languages before it only.
    [[nodiscard]] QStringList languagesBeforeEnglish(
        const QStringList& uiLanguages);

    class ApplicationTranslator : public TranslatorInterface
    {
    public:
        explicit ApplicationTranslator(LoggerPtr loggerInterface);

        void addAdditionalTranslationFilePath(const QDir& path,
                                              const QString& fileName) override;

        void installTranslations(const QDir& path,
                                 const QString& fileName) override;

        void removeTranslations(const QDir& path,
                                const QString& fileName) override;

        [[nodiscard]] std::set<std::string> getAvailableTranslations()
            const override;

    private:
        [[nodiscard]] std::set<std::string> fetchLanguages(
            const QStringList& languageFiles) const;

        void installNewTranslator(const QDir& path, const QString& fileName);

        static QString extractLocaleFromFileName(const QString& languageFile);

        LoggerPtr logger;

        QTranslator m_qtTranslator;
        // By absolute path and file name.
        std::map<std::pair<QString, QString>, std::unique_ptr<QTranslator>>
            m_translators;
        std::map<std::string, std::string> m_translationFilePaths;
    };
} // namespace aide::gui

#endif // AIDE_APPLICATIONTRANSLATOR_HPP
