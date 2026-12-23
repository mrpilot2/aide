#ifndef AIDE_APPLICATIONTRANSLATOR_HPP
#define AIDE_APPLICATIONTRANSLATOR_HPP

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <QString>
#include <QTranslator>

#include <aide/gui/translatorinterface.hpp>
#include <aide/loggerinterface.hpp>

class QDir;

namespace aide::gui
{
    class ApplicationTranslator : public TranslatorInterface
    {
    public:
        explicit ApplicationTranslator(LoggerPtr loggerInterface);

        void addAdditionalTranslationFilePath(const QDir& path,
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
        std::vector<std::shared_ptr<QTranslator>> m_translator;
        std::map<std::string, std::string> m_translationFilePaths;
    };
} // namespace aide::gui

#endif // AIDE_APPLICATIONTRANSLATOR_HPP
