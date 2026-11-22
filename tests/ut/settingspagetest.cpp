#include <memory>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QGraphicsOpacityEffect>
#include <QGroupBox>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QWidget>

#include <aide/appearancemanager.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/settings/settingspage.hpp>

#include "mocksettings.hpp"
#include "mocksettingspage.hpp"

using aide::AppearanceManager;
using aide::HierarchicalId;
using aide::core::SettingsPage;
using aide::test::MockSettings;
using aide::test::MockSettingsPage;

namespace
{
    class ContentSettingsPage : public SettingsPage
    {
    public:
        ContentSettingsPage()
            : SettingsPage(HierarchicalId("Test")("Content"))
            , pageWidget{std::make_unique<QWidget>()}
        {}

        QWidget* widget() override { return pageWidget.get(); }

        [[nodiscard]] bool isModified() const override { return false; }

        void reset() override {}

        void apply() override {}

    private:
        std::unique_ptr<QWidget> pageWidget;
    };
} // namespace

TEST_CASE("Any settings page")
{
    SECTION("stores the group it belongs to")
    {
        const auto expectedId{HierarchicalId("Test")("Mock")};

        const MockSettingsPage page;

        REQUIRE(expectedId == page.group());
    }
}

TEST_CASE("Searching a settings page")
{
    ContentSettingsPage page;

    SECTION("matches text contained in a child label")
    {
        auto* label = new QLabel("Enable dark mode", page.widget());
        (void)label;

        REQUIRE(page.matches("dark"));
    }

    SECTION("matches case-insensitively")
    {
        auto* label = new QLabel("Enable dark mode", page.widget());
        (void)label;

        REQUIRE(page.matches("DARK"));
    }

    SECTION("matches text contained in a child check box")
    {
        auto* checkBox = new QCheckBox("Show line numbers", page.widget());
        (void)checkBox;

        REQUIRE(page.matches("line numbers"));
    }

    SECTION("does not match when no child contains the pattern")
    {
        auto* label = new QLabel("Enable dark mode", page.widget());
        (void)label;

        REQUIRE_FALSE(page.matches("nonexistent"));
    }

    SECTION("matches when the words are spread across different widgets")
    {
        auto* first  = new QLabel("Font family", page.widget());
        auto* second = new QCheckBox("Show line numbers", page.widget());
        (void)first;
        (void)second;

        REQUIRE(page.matches("font numbers"));
    }

    SECTION("matches when only one of several words is present")
    {
        auto* label = new QLabel("Enable dark mode", page.widget());
        (void)label;

        REQUIRE(page.matches("dark nonexistent"));
    }

    SECTION("does not match when none of the words are present")
    {
        auto* label = new QLabel("Enable dark mode", page.widget());
        (void)label;

        REQUIRE_FALSE(page.matches("foo bar"));
    }
}

TEST_CASE("Scoring a settings page against search words")
{
    using Catch::Matchers::WithinAbs;
    constexpr auto tolerance = 0.0001;

    // "font" (4 chars) covers "Font:" (5 chars).
    constexpr auto kFontExact = 0.8;
    // "font" (4 chars) buried in "Change font size" (16 chars).
    constexpr auto kFontBuried = 0.25;
    // "font" 0.8 against "Font:" + "size" 1.0 against "Size".
    constexpr auto kFontPlusSizeExact = 1.8;

    ContentSettingsPage page;

    SECTION("scores an exact-word label higher than a buried one")
    {
        auto* exact = new QLabel("Font:", page.widget());
        (void)exact;

        REQUIRE_THAT(page.score(QStringList{"font"}),
                     WithinAbs(kFontExact, tolerance));
    }

    SECTION("scores a word buried in a longer label low")
    {
        auto* buried = new QLabel("Change font size", page.widget());
        (void)buried;

        REQUIRE_THAT(page.score(QStringList{"font"}),
                     WithinAbs(kFontBuried, tolerance));
    }

    SECTION("takes the best-scoring widget for a word")
    {
        auto* buried = new QLabel("Change font size", page.widget());
        auto* exact  = new QLabel("Font:", page.widget());
        (void)buried;
        (void)exact;

        REQUIRE_THAT(page.score(QStringList{"font"}),
                     WithinAbs(kFontExact, tolerance));
    }

    SECTION("sums the best per-word scores across widgets")
    {
        auto* label    = new QLabel("Font:", page.widget());
        auto* checkBox = new QCheckBox("Size", page.widget());
        (void)label;
        (void)checkBox;

        REQUIRE_THAT(page.score(QStringList{"font", "size"}),
                     WithinAbs(kFontPlusSizeExact, tolerance));
    }

    SECTION("scores a page with no matching widget as 0")
    {
        auto* label = new QLabel("Editor", page.widget());
        (void)label;

        REQUIRE_THAT(page.score(QStringList{"font"}),
                     WithinAbs(0.0, tolerance));
    }
}

namespace
{
    // The highlight is drawn by aIDE's application style sheet for widgets
    // flagged with the aideSearchMatch property; no local style sheet.
    [[nodiscard]] bool isSearchMatch(const QWidget* widget)
    {
        return widget->property("aideSearchMatch").toBool() &&
               widget->styleSheet().isEmpty();
    }
} // namespace

TEST_CASE("Highlighting a settings page")
{
    ContentSettingsPage page;

    SECTION("flags a matching label as a search match")
    {
        auto* label = new QLabel("Enable dark mode", page.widget());

        page.highlight("dark");

        REQUIRE(isSearchMatch(label));
    }

    SECTION("does not highlight a label that does not match")
    {
        auto* matching    = new QLabel("Enable dark mode", page.widget());
        auto* nonMatching = new QLabel("Show line numbers", page.widget());

        page.highlight("dark");

        REQUIRE(isSearchMatch(matching));
        REQUIRE_FALSE(isSearchMatch(nonMatching));
    }

    SECTION("flags a matching check box as a search match")
    {
        auto* checkBox = new QCheckBox("Show line numbers", page.widget());

        page.highlight("line numbers");

        REQUIRE(isSearchMatch(checkBox));
    }

    SECTION("updates highlights when the search pattern changes")
    {
        auto* label    = new QLabel("Enable dark mode", page.widget());
        auto* checkBox = new QCheckBox("Show line numbers", page.widget());

        page.highlight("dark");
        page.highlight("line numbers");

        REQUIRE_FALSE(isSearchMatch(label));
        REQUIRE(isSearchMatch(checkBox));
    }

    SECTION("removes all highlights when the search is cleared")
    {
        auto* label = new QLabel("Enable dark mode", page.widget());

        page.highlight("dark");
        page.highlight("");

        REQUIRE_FALSE(isSearchMatch(label));
    }

    SECTION("flags a matching group box as a search match")
    {
        auto* groupBox = new QGroupBox("Editor settings", page.widget());

        page.highlight("editor");

        REQUIRE(isSearchMatch(groupBox));
    }
}

TEST_CASE("Highlighting a settings page sets no local style sheet")
{
    ContentSettingsPage page;
    auto* label    = new QLabel("Enable dark mode", page.widget());
    auto* checkBox = new QCheckBox("Dark icons", page.widget());
    auto* groupBox = new QGroupBox("Dark corner", page.widget());

    page.highlight("dark");
    REQUIRE(label->styleSheet().isEmpty());
    REQUIRE(checkBox->styleSheet().isEmpty());
    REQUIRE(groupBox->styleSheet().isEmpty());

    page.highlight("");
    REQUIRE(label->styleSheet().isEmpty());
    REQUIRE_FALSE(label->property("aideSearchMatch").toBool());
}

TEST_CASE(
    "The settings page search highlight border comes from the "
    "application style sheet")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.applyAppearance("Light", QApplication::font().family(),
                            QApplication::font().pointSize());

    ContentSettingsPage page;
    auto* label = new QLabel("Enable dark mode", page.widget());
    page.widget()->show();
    QApplication::processEvents();
    const auto unhighlighted = label->contentsRect();

    page.highlight("dark");
    QApplication::processEvents();
    REQUIRE(label->contentsRect().width() < unhighlighted.width());

    page.highlight("");
    QApplication::processEvents();
    REQUIRE(label->contentsRect() == unhighlighted);
}

namespace
{
    [[nodiscard]] bool isDimmed(const QWidget* widget)
    {
        const auto* effect = qobject_cast<const QGraphicsOpacityEffect*>(
            widget->graphicsEffect());
        return effect != nullptr && effect->opacity() < 1.0;
    }
} // namespace

TEST_CASE("Graying out non-matching content on a settings page")
{
    ContentSettingsPage page;

    SECTION("dims a non-matching label while a search is active")
    {
        auto* nonMatching = new QLabel("Show line numbers", page.widget());

        page.highlight("dark");

        REQUIRE(isDimmed(nonMatching));
    }

    SECTION("keeps a matching label at full opacity with its border")
    {
        auto* matching = new QLabel("Enable dark mode", page.widget());

        page.highlight("dark");

        REQUIRE_FALSE(isDimmed(matching));
        REQUIRE(isSearchMatch(matching));
    }

    SECTION("dims non-matching buttons and group boxes too")
    {
        auto* button   = new QPushButton("Show line numbers", page.widget());
        auto* groupBox = new QGroupBox("Editor settings", page.widget());

        page.highlight("dark");

        REQUIRE(isDimmed(button));
        REQUIRE(isDimmed(groupBox));
    }

    SECTION("removes the dimming from all widgets when the search is cleared")
    {
        auto* nonMatching = new QLabel("Show line numbers", page.widget());

        page.highlight("dark");
        page.highlight("");

        REQUIRE_FALSE(isDimmed(nonMatching));
    }

    SECTION("re-evaluates dimming when the search pattern changes")
    {
        auto* label = new QLabel("Enable dark mode", page.widget());

        page.highlight("dark");
        page.highlight("line");

        REQUIRE(isDimmed(label));
    }

    SECTION("dims non-text input controls while a search is active")
    {
        auto* comboBox = new QComboBox(page.widget());
        auto* lineEdit = new QLineEdit(page.widget());
        auto* spinBox  = new QSpinBox(page.widget());
        auto* slider   = new QSlider(page.widget());

        page.highlight("dark");

        REQUIRE(isDimmed(comboBox));
        REQUIRE(isDimmed(lineEdit));
        REQUIRE(isDimmed(spinBox));
        REQUIRE(isDimmed(slider));
    }

    SECTION("removes dimming from input controls when the search is cleared")
    {
        auto* comboBox = new QComboBox(page.widget());
        auto* spinBox  = new QSpinBox(page.widget());

        page.highlight("dark");
        page.highlight("");

        REQUIRE_FALSE(isDimmed(comboBox));
        REQUIRE_FALSE(isDimmed(spinBox));
    }

    SECTION("does not doubly dim the editor embedded in a spin box")
    {
        auto* spinBox = new QSpinBox(page.widget());

        page.highlight("dark");

        auto* embedded = spinBox->findChild<QLineEdit*>();
        REQUIRE(embedded != nullptr);
        REQUIRE_FALSE(isDimmed(embedded));
    }

    SECTION("dims arbitrary widget types the client may use")
    {
        auto* textEdit  = new QTextEdit(page.widget());
        auto* plainEdit = new QPlainTextEdit(page.widget());
        auto* keyEdit   = new QKeySequenceEdit(page.widget());
        auto* dateEdit  = new QDateEdit(page.widget());

        page.highlight("dark");

        REQUIRE(isDimmed(textEdit));
        REQUIRE(isDimmed(plainEdit));
        REQUIRE(isDimmed(keyEdit));
        REQUIRE(isDimmed(dateEdit));
    }

    SECTION("keeps a match and its container bright while dimming siblings")
    {
        auto* container = new QWidget(page.widget());
        auto* layout    = new QVBoxLayout(container);
        auto* match     = new QLabel("Enable dark mode", container);
        auto* sibling   = new QLineEdit(container);
        layout->addWidget(match);
        layout->addWidget(sibling);

        page.highlight("dark");

        REQUIRE_FALSE(isDimmed(match));
        REQUIRE(isSearchMatch(match));
        REQUIRE_FALSE(isDimmed(container));
        REQUIRE(isDimmed(sibling));
    }
}

TEST_CASE("A settings page that does not declare a help topic",
          "[SettingsPage]")
{
    const MockSettingsPage page;

    REQUIRE(page.helpTopicId().isEmpty());
}
