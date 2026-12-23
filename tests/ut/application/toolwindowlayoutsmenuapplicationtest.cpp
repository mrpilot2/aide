#include <algorithm>
#include <array>
#include <functional>
#include <map>
#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPoint>
#include <QPushButton>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTimer>
#include <QVariant>

#include <aide/aideconstants.hpp>
#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/mainwindowinterface.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "toolwindowtestfixture.hpp"

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;
using aide::constants::CONSTANTS;

namespace
{
    using aide::test::entries;

    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT{HierarchicalId("Test Project")};

    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId LAYOUTS{CONSTANTS().MENU_WINDOW.addLevel("Layouts")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId DEFAULT_LAYOUT{LAYOUTS.addLevel("Default")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId SAVE_AS_NEW{
        LAYOUTS.addLevel("Save Current Layout as New")};

    // An Application with Tool Windows on and a visible Project Tool Window
    // at Left/Primary. Starts without stored layouts.
    struct LayoutsApplication : aide::test::ToolWindowTestApplication
    {
        LayoutsApplication()
            : ToolWindowTestApplication{prepare(), {.emptySettings = true}}
        {
            app.mainWindow()->setCentralWidget(new QLineEdit("central"));
            manager().registerToolWindow(
                ToolWindowDescriptor{PROJECT, "Project"}.setInitiallyVisible(
                    true),
                new QLabel("project"));
        }

        [[nodiscard]] QMenu* layoutsMenu() const
        {
            for (const auto* action : app.mainWindow()->menuBar()->actions()) {
                if (action->text() != "&Window") { continue; }
                for (const auto* entry : action->menu()->actions()) {
                    if (entry->text() == "Layouts") { return entry->menu(); }
                }
            }
            return nullptr;
        }
    };

    // Lets @p menu bring itself up to date, as it does before it opens.
    void update(QMenu& menu)
    {
        menu.popup(QPoint{});
        menu.close();
    }

    QAction* entry(QMenu& menu, const QString& text)
    {
        update(menu);
        for (auto* action : menu.actions()) {
            if (action->text() == text) { return action; }
        }
        return nullptr;
    }

    QMenu* submenu(QMenu& menu, const QString& text)
    {
        auto* const action = entry(menu, text);
        return action == nullptr ? nullptr : action->menu();
    }

    // What the layout name dialog showed, and the name typed into it.
    struct NameDialog
    {
        bool shown{false};
        QString initialName;
        QString title;
    };

    // Triggers @p action, which opens the layout name dialog, and types
    // @p name into it. Runs inside the dialog's event loop, so it records
    // what it sees instead of asserting. Confirms the dialog if
    // @p confirm and its OK button is enabled, otherwise cancels it;
    // @p okEnabled tells whether OK was enabled for @p name.
    NameDialog answerNameDialog(QAction& action, const QString& name,
                                bool confirm = true, bool* okEnabled = nullptr)
    {
        NameDialog seen;
        QTimer timer;
        timer.setInterval(0);
        QObject::connect(&timer, &QTimer::timeout, &timer, [&] {
            auto* dialog =
                qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (dialog == nullptr) { return; }
            timer.stop();
            seen.shown       = true;
            seen.title       = dialog->windowTitle();
            auto* const edit = dialog->findChild<QLineEdit*>("aide_layoutName");
            auto* const okButton =
                dialog->findChild<QDialogButtonBox*>()->button(
                    QDialogButtonBox::Ok);
            if (edit != nullptr && okButton != nullptr) {
                seen.initialName = edit->text();
                edit->setText(name);
                if (okEnabled != nullptr) {
                    *okEnabled = okButton->isEnabled();
                }
                if (confirm && okButton->isEnabled()) {
                    okButton->click();
                    return;
                }
            }
            dialog->reject();
        });
        timer.start();
        action.trigger();
        return seen;
    }
} // namespace

TEST_CASE("The Window menu starts with Layouts", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const LayoutsApplication fixture;
    auto* const layouts = fixture.layoutsMenu();
    REQUIRE(layouts != nullptr);

    update(*layouts);

    REQUIRE(entries(*layouts) == QStringList{"Default", "Custom", QString{},
                                             "Save Current Layout as New…"});
}

TEST_CASE("Default and Save Current Layout as New are in the Keymap",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const LayoutsApplication fixture;
    const auto& actions = fixture.app.actionRegistry()->actions();

    REQUIRE(actions.contains(DEFAULT_LAYOUT));
    REQUIRE(actions.contains(SAVE_AS_NEW));
}

TEST_CASE("Save Current Layout as New saves under the name the user gives",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const LayoutsApplication fixture;
    fixture.manager().moveTo(PROJECT, ToolWindowAnchor::Right,
                             ToolWindowSplit::Primary);

    const auto seen =
        answerNameDialog(*fixture.action(SAVE_AS_NEW), "Debugging");

    REQUIRE(seen.shown);
    REQUIRE(seen.title == "Save Current Layout as New");
    REQUIRE(fixture.manager().layouts() == QStringList{"Debugging"});
    fixture.manager().applyDefaultLayout();
    REQUIRE(fixture.manager().applyLayout("Debugging"));
    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Right);
}

TEST_CASE("The name dialog accepts no empty or taken name", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const LayoutsApplication fixture;
    REQUIRE(fixture.manager().saveLayoutAs("Taken"));
    auto* const save = fixture.action(SAVE_AS_NEW);

    bool okEnabled{true};
    answerNameDialog(*save, "  ", true, &okEnabled);
    REQUIRE_FALSE(okEnabled);
    answerNameDialog(*save, "Taken", true, &okEnabled);
    REQUIRE_FALSE(okEnabled);
    answerNameDialog(*save, "Free", false, &okEnabled);
    REQUIRE(okEnabled);

    REQUIRE(fixture.manager().layouts() == QStringList{"Taken"});
}

TEST_CASE("Custom lists the saved layouts and applies the chosen one",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const LayoutsApplication fixture;
    REQUIRE(fixture.manager().saveLayoutAs("Visible"));
    fixture.manager().hide(PROJECT);
    REQUIRE(fixture.manager().saveLayoutAs("Hidden"));
    auto* const custom = submenu(*fixture.layoutsMenu(), "Custom");
    REQUIRE(custom != nullptr);
    update(*custom);
    REQUIRE(entries(*custom) ==
            QStringList{"Visible", "Hidden", QString{}, "Rename", "Delete"});

    entry(*custom, "Visible")->trigger();

    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE(fixture.manager().appliedLayout() == "Visible");
}

TEST_CASE("Custom says so when there are no saved layouts", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const LayoutsApplication fixture;
    auto* const custom = submenu(*fixture.layoutsMenu(), "Custom");
    REQUIRE(custom != nullptr);

    auto* const none = entry(*custom, "No saved layouts");

    REQUIRE(none != nullptr);
    REQUIRE_FALSE(none->isEnabled());
    REQUIRE(entries(*custom) == QStringList{"No saved layouts"});
}

TEST_CASE("The last applied layout is checked", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const LayoutsApplication fixture;
    REQUIRE(fixture.manager().saveLayoutAs("First"));
    REQUIRE(fixture.manager().saveLayoutAs("Second"));
    auto& layouts      = *fixture.layoutsMenu();
    auto* const custom = submenu(layouts, "Custom");
    REQUIRE(custom != nullptr);

    REQUIRE(fixture.manager().applyLayout("Second"));
    // Changing the arrangement keeps the check where it is.
    fixture.manager().hide(PROJECT);

    REQUIRE(entry(*custom, "Second")->isChecked());
    REQUIRE_FALSE(entry(*custom, "First")->isChecked());
    REQUIRE_FALSE(entry(layouts, "Default")->isChecked());

    fixture.action(DEFAULT_LAYOUT)->trigger();

    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE(entry(layouts, "Default")->isChecked());
    REQUIRE_FALSE(entry(*custom, "Second")->isChecked());
}

TEST_CASE("Rename in Custom renames the chosen layout", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const LayoutsApplication fixture;
    REQUIRE(fixture.manager().saveLayoutAs("First"));
    REQUIRE(fixture.manager().saveLayoutAs("Second"));
    auto* const custom = submenu(*fixture.layoutsMenu(), "Custom");
    REQUIRE(custom != nullptr);
    auto* const rename = submenu(*custom, "Rename");
    REQUIRE(rename != nullptr);
    update(*rename);
    REQUIRE(entries(*rename) == QStringList{"First", "Second"});

    const auto seen = answerNameDialog(*entry(*rename, "First"), "Renamed");

    REQUIRE(seen.initialName == "First");
    REQUIRE(seen.title == "Rename Layout");
    REQUIRE(fixture.manager().layouts() == QStringList{"Renamed", "Second"});
}

TEST_CASE("Delete in Custom deletes the chosen layout", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const LayoutsApplication fixture;
    REQUIRE(fixture.manager().saveLayoutAs("First"));
    REQUIRE(fixture.manager().saveLayoutAs("Second"));
    auto* const custom = submenu(*fixture.layoutsMenu(), "Custom");
    REQUIRE(custom != nullptr);
    auto* const remove = submenu(*custom, "Delete");
    REQUIRE(remove != nullptr);

    entry(*remove, "First")->trigger();

    REQUIRE(fixture.manager().layouts() == QStringList{"Second"});
}

namespace
{
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId CUSTOM{LAYOUTS.addLevel("Custom")};

    // The IDs of a layout's entries in Custom, Custom ▸ Rename and Custom ▸
    // Delete. @p name must outlive the IDs.
    struct LayoutIds
    {
        HierarchicalId apply;
        HierarchicalId rename;
        HierarchicalId remove;
    };

    LayoutIds layoutIds(const char* name)
    {
        return {.apply  = CUSTOM.addLevel(name),
                .rename = CUSTOM.addLevel("Rename").addLevel(name),
                .remove = CUSTOM.addLevel("Delete").addLevel(name)};
    }

    bool isRegistered(const aide::Application& app, const HierarchicalId& id)
    {
        return app.actionRegistry()->actions().contains(id);
    }
} // namespace

TEST_CASE("Each saved layout's Custom entries are in the Keymap",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const LayoutsApplication fixture;
    const auto debugging = layoutIds("Debugging");
    REQUIRE_FALSE(isRegistered(fixture.app, debugging.apply));

    REQUIRE(fixture.manager().saveLayoutAs("Debugging"));

    REQUIRE(isRegistered(fixture.app, debugging.apply));
    REQUIRE(isRegistered(fixture.app, debugging.rename));
    REQUIRE(isRegistered(fixture.app, debugging.remove));
    REQUIRE(fixture.action(debugging.apply)->text() == "Debugging");
    // The Keymap shows them in the Custom menu and its submenus.
    REQUIRE(fixture.app.actionRegistry()->getMenuContainer(CUSTOM));
    REQUIRE(fixture.app.actionRegistry()->getMenuContainer(
        CUSTOM.addLevel("Rename")));
    REQUIRE(fixture.app.actionRegistry()->getMenuContainer(
        CUSTOM.addLevel("Delete")));

    fixture.manager().hide(PROJECT);
    fixture.action(debugging.apply)->trigger();
    REQUIRE(fixture.manager().isVisible(PROJECT));
}

TEST_CASE("Renaming or deleting a layout updates its Keymap entries",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const LayoutsApplication fixture;
    REQUIRE(fixture.manager().saveLayoutAs("First"));
    const auto first   = layoutIds("First");
    const auto renamed = layoutIds("Renamed");

    REQUIRE(fixture.manager().renameLayout("First", "Renamed"));

    REQUIRE_FALSE(isRegistered(fixture.app, first.apply));
    REQUIRE_FALSE(isRegistered(fixture.app, first.rename));
    REQUIRE_FALSE(isRegistered(fixture.app, first.remove));
    REQUIRE(isRegistered(fixture.app, renamed.apply));

    REQUIRE(fixture.manager().deleteLayout("Renamed"));

    REQUIRE_FALSE(isRegistered(fixture.app, renamed.apply));
    REQUIRE_FALSE(isRegistered(fixture.app, renamed.rename));
    REQUIRE_FALSE(isRegistered(fixture.app, renamed.remove));
}

TEST_CASE("A layout's ID stays one level when its name has a slash",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const LayoutsApplication fixture;

    REQUIRE(fixture.manager().saveLayoutAs("Debug/Release"));

    const auto& actions = fixture.app.actionRegistry()->actions();
    const auto it = std::ranges::find_if(actions, [](const auto& registered) {
        return registered.second.action != nullptr &&
               registered.second.action->text() == "Debug/Release" &&
               registered.first.name().starts_with(CUSTOM.name() + "/") &&
               std::ranges::distance(registered.first) ==
                   std::ranges::distance(CUSTOM) + 1;
    });
    REQUIRE(it != actions.end());
}

TEST_CASE("A shortcut on a layout survives a restart and a rename",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const aide::test::StoredSettingsGuard guard;
    const QKeySequence shortcut{Qt::CTRL | Qt::ALT | Qt::Key_L};
    const auto debugging = layoutIds("Debugging");
    {
        const aide::test::ToolWindowTestApplication first;
        REQUIRE(first.manager().saveLayoutAs("Debugging"));
        first.app.actionRegistry()->modifyShortcutsForAction(debugging.apply,
                                                             {shortcut});
        first.exit();
    }
    const aide::test::ToolWindowTestApplication second;

    REQUIRE(second.action(debugging.apply)->shortcut() == shortcut);

    REQUIRE(second.manager().renameLayout("Debugging", "Reviewing"));

    REQUIRE(second.action(layoutIds("Reviewing").apply)->shortcut() ==
            shortcut);
}
