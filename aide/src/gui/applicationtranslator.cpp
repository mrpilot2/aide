#include "applicationtranslator.hpp"

#include <QApplication>
#include <QDir>
#include <QLibraryInfo>
#include <QtCore/QDirIterator>
#include <QtGlobal>

using aide::gui::ApplicationTranslator;

extern int qInitResources_translations();

namespace
{
    const QDir& libraryTranslationPath(const aide::LoggerPtr& logger)
    {
        try {
            static const QDir libTranslationPath{":/aide_library_translations"};
            return libTranslationPath;
        }
        catch (...) {
            logger->critical(
                "ApplicationTranslator: Could not create static storage "
                "duration "
                "library translation path");
            std::terminate();
        }
    }
} // namespace

QStringList aide::gui::languagesBeforeEnglish(const QStringList& uiLanguages)
{
    QStringList result;
    for (const auto& language : uiLanguages) {
        if (QLocale(language).language() == QLocale::English) { break; }
        result.append(language);
    }
    return result;
}

ApplicationTranslator::ApplicationTranslator(LoggerPtr loggerInterface)
    : logger{std::move(loggerInterface)}
{
    qInitResources_translations();

    logger->info(
        "Current application language is {}",
        QLocale::languageToString(QLocale::system().language()).toStdString());

    [[maybe_unused]] auto res{m_qtTranslator.load(
        "qt_" + QLocale::system().name(),
        QLibraryInfo::path(QLibraryInfo::TranslationsPath))};

    QApplication::installTranslator(&m_qtTranslator);

    installNewTranslator(libraryTranslationPath(logger), QLatin1String("aide"));
}

void ApplicationTranslator::addAdditionalTranslationFilePath(
    const QDir& path, const QString& fileName)
{
    m_translationFilePaths.insert(std::make_pair(
        path.absolutePath().toStdString(), fileName.toStdString()));

    installNewTranslator(path, fileName);
}

void ApplicationTranslator::installTranslations(const QDir& path,
                                                const QString& fileName)
{
    // Unlike for the client's files, a missing English file mustn't let the
    // lookup go on to a language the rest of the application isn't in.
    auto translator = std::make_unique<QTranslator>();
    for (const auto& language :
         languagesBeforeEnglish(QLocale().uiLanguages())) {
        if (translator->load(QLocale(language), fileName, QLatin1String("_"),
                             path.absolutePath())) {
            QApplication::installTranslator(translator.get());
            break;
        }
    }
    m_translators.insert_or_assign({path.absolutePath(), fileName},
                                   std::move(translator));
}

void ApplicationTranslator::removeTranslations(const QDir& path,
                                               const QString& fileName)
{
    // A QTranslator removes itself from the application when destroyed.
    m_translators.erase({path.absolutePath(), fileName});

    const auto found =
        m_translationFilePaths.find(path.absolutePath().toStdString());
    if (found != m_translationFilePaths.end() &&
        found->second == fileName.toStdString()) {
        m_translationFilePaths.erase(found);
    }
}

void ApplicationTranslator::installNewTranslator(const QDir& path,
                                                 const QString& fileName)
{
    auto translator = std::make_unique<QTranslator>();
    // Follows QLocale(): Qt's lookup of its UI languages, else the source
    // texts, which are English.
    if (translator->load(QLocale(), fileName, QLatin1String("_"),
                         path.absolutePath())) {
        QApplication::installTranslator(translator.get());
    }
    m_translators.insert_or_assign({path.absolutePath(), fileName},
                                   std::move(translator));
}

std::set<std::string> ApplicationTranslator::getAvailableTranslations() const
{
    std::set<std::string> appLanguages{};

    for (const auto& pair : m_translationFilePaths) {
        const QDir directory(QString::fromStdString(pair.first));
        auto appLanguageFiles = directory.entryList(
            QStringList(QString::fromStdString(pair.second) + "*.qm"));

        const auto appLanguagesInCurrentPath{fetchLanguages(appLanguageFiles)};
        appLanguages.insert(appLanguagesInCurrentPath.begin(),
                            appLanguagesInCurrentPath.end());
    }

    if (appLanguages.empty()) {
        std::set<std::string> languages{};

        const auto languageFiles =
            libraryTranslationPath(logger).entryList(QStringList("*.qm"));

        const auto languagesInCurrentPath{fetchLanguages(languageFiles)};
        languages.insert(languagesInCurrentPath.begin(),
                         languagesInCurrentPath.end());
        return languages;
    }
    return appLanguages;
}

std::set<std::string> ApplicationTranslator::fetchLanguages(
    const QStringList& languageFiles) const
{
    std::set<std::string> languages;

    for (const auto& languageFile : languageFiles) {
        const QLocale locale{extractLocaleFromFileName(languageFile)};

        const QString languageString(
            QLocale::languageToString(locale.language()) + QLatin1String(" (") +
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
            QLocale::territoryToString(locale.territory()) + QLatin1Char(')'));
#else
            QLocale::countryToString(locale.country()) + QLatin1Char(')'));
#endif

        languages.emplace(languageString.toStdString());
        logger->debug("Found language {} in file {}",
                      languageString.toStdString(), languageFile.toStdString());
    }
    return languages;
}

QString ApplicationTranslator::extractLocaleFromFileName(
    const QString& languageFile)
{
    const auto start = languageFile.indexOf(QLatin1Char('_')) + 1;
    const auto end   = languageFile.lastIndexOf(QLatin1Char('.'));
    return languageFile.mid(start, end - start);
}
