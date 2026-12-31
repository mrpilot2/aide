#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QDir>
#include <QLocale>

#include "applicationtranslator.hpp"
#include "defaultlocaleguard.hpp"
#include "nulllogger.hpp"

using aide::gui::ApplicationTranslator;
using aide::test::NullLogger;

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
TEST_CASE("Default ApplicationTranslator")
{
    SECTION(" finds at least two languages by default")
    {
        const ApplicationTranslator translator(std::make_shared<NullLogger>());

        REQUIRE(translator.getAvailableTranslations().size() >= 2);
    }

    SECTION(" finds at least german and english by default")
    {
        const ApplicationTranslator translator(std::make_shared<NullLogger>());

        const std::set availableTranslations{
            translator.getAvailableTranslations()};

        // On Ubuntu 20.04 United States is written with a space, on older
        // ubuntu version, there is no space
        REQUIRE((availableTranslations.contains("English (United States)") ||
                 availableTranslations.contains("English (UnitedStates)")));
        REQUIRE(availableTranslations.contains("German (Germany)"));
    }

    SECTION(" allows to translate a standard library string")
    {
        QLocale::setDefault(QLocale(QLocale::German));
        const ApplicationTranslator translator(std::make_shared<NullLogger>());

        REQUIRE(QApplication::translate("aide::gui::MainWindow", "Quit") ==
                QString("Beenden"));
    }
}

TEST_CASE("ApplicationTranslator with additional path")
{
    SECTION(" finds only application languages")
    {
        ApplicationTranslator translator(std::make_shared<NullLogger>());

        translator.addAdditionalTranslationFilePath(QDir(":/ut_translations"),
                                                    QString("ut"));
        REQUIRE(translator.getAvailableTranslations().size() == 1);

        const std::set availableTranslations{
            translator.getAvailableTranslations()};
        REQUIRE(availableTranslations.contains("Swedish (Sweden)"));
    }

    SECTION(" is able to translate to application language")
    {
        QLocale::setDefault(QLocale(QLocale::Swedish));
        ApplicationTranslator translator(std::make_shared<NullLogger>());

        translator.addAdditionalTranslationFilePath(QDir(":/ut_translations"),
                                                    QString("ut"));

        REQUIRE(QApplication::translate("Unit Test", "Translation") ==
                QString("Översättning"));
    }
}

namespace
{
    // Switches the application language to Swedish, which the unit test
    // translations have, for the test.
    struct SwedishFixture
    {
        SwedishFixture() { QLocale::setDefault(QLocale(QLocale::Swedish)); }

        aide::test::DefaultLocaleGuard restoreLocale;
    };
} // namespace

TEST_CASE_METHOD(SwedishFixture,
                 "Installed translations translate to the application language")
{
    ApplicationTranslator translator(std::make_shared<NullLogger>());

    translator.installTranslations(QDir(":/ut_translations"), QString("ut"));

    REQUIRE(QApplication::translate("Unit Test", "Translation") ==
            QString("Översättning"));
}

TEST_CASE_METHOD(SwedishFixture,
                 "Installed translations don't offer their languages")
{
    ApplicationTranslator translator(std::make_shared<NullLogger>());

    translator.installTranslations(QDir(":/ut_translations"), QString("ut"));

    REQUIRE_FALSE(
        translator.getAvailableTranslations().contains("Swedish (Sweden)"));
    REQUIRE(translator.getAvailableTranslations().contains("German (Germany)"));
}

TEST_CASE_METHOD(SwedishFixture, "Removed translations translate no more")
{
    ApplicationTranslator translator(std::make_shared<NullLogger>());
    translator.installTranslations(QDir(":/ut_translations"), QString("ut"));

    translator.removeTranslations(QDir(":/ut_translations"), QString("ut"));

    REQUIRE(QApplication::translate("Unit Test", "Translation") ==
            QString("Translation"));
}

TEST_CASE_METHOD(SwedishFixture,
                 "ApplicationTranslator removes an additional path")
{
    ApplicationTranslator translator(std::make_shared<NullLogger>());
    translator.addAdditionalTranslationFilePath(QDir(":/ut_translations"),
                                                QString("ut"));

    translator.removeTranslations(QDir(":/ut_translations"), QString("ut"));

    REQUIRE(QApplication::translate("Unit Test", "Translation") ==
            QString("Translation"));
    REQUIRE_FALSE(
        translator.getAvailableTranslations().contains("Swedish (Sweden)"));
}

TEST_CASE("ApplicationTranslator ignores removing what it didn't install")
{
    ApplicationTranslator translator(std::make_shared<NullLogger>());
    const auto before = translator.getAvailableTranslations();

    translator.removeTranslations(QDir(":/nothing"), QString("none"));

    REQUIRE(translator.getAvailableTranslations() == before);
}

TEST_CASE("Installed translations end at the first English UI language")
{
    using aide::gui::languagesBeforeEnglish;

    REQUIRE(languagesBeforeEnglish({"en-US", "de-DE"}).isEmpty());
    REQUIRE(languagesBeforeEnglish({"en"}).isEmpty());
    REQUIRE(languagesBeforeEnglish({"de-DE", "en", "fr"}) ==
            QStringList{"de-DE"});
    REQUIRE(languagesBeforeEnglish({"sv-SE", "de"}) ==
            QStringList{"sv-SE", "de"});
}
