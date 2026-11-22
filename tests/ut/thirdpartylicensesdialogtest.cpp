#include <catch2/catch_test_macros.hpp>

#include <QTextBrowser>
#include <QWidget>

#include "thirdpartylicensesdialog.hpp"

using aide::gui::ThirdPartyLicensesDialog;

TEST_CASE("The third-party licenses dialog sets no local style sheet",
          "[ThirdPartyLicensesDialog]")
{
    const ThirdPartyLicensesDialog dialog;

    REQUIRE(dialog.styleSheet().isEmpty());
    const auto children = dialog.findChildren<QWidget*>();
    for (const auto* child : children) {
        REQUIRE(child->styleSheet().isEmpty());
    }
}

TEST_CASE("The third-party licenses text has a stable object name",
          "[ThirdPartyLicensesDialog]")
{
    const ThirdPartyLicensesDialog dialog;

    REQUIRE(dialog.findChild<QTextBrowser*>("aideThirdPartyLicensesText") !=
            nullptr);
}
