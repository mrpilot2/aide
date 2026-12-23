#include "applicationclose.hpp"

#include <utility>

#include <aide/settingsinterface.hpp>

#include "closecheckregistry.hpp"
#include "settings/commonsettingskeys.hpp"

using aide::core::ApplicationClose;
using aide::core::ApplicationCloseViewWeakPtr;
using aide::core::settings::KEYS;

ApplicationClose::ApplicationClose(ApplicationCloseViewWeakPtr v,
                                   SettingsInterface& s,
                                   const CloseCheckRegistry& checks)
    : view{std::move(v)}
    , settings{s}
    , closeChecks{checks}
{}

bool ApplicationClose::isCloseAllowed() const
{
    if (!closeChecks.runCloseChecks()) { return false; }

    const auto ptr = view.lock();

    const auto askForExitConfirmation =
        settings.value(KEYS().SYSTEM.ASK_EXIT_CONFIRMATION, true);

    if (askForExitConfirmation.toBool()) {
        const auto& [userSelection, dontAskAgain] =
            ptr->letUserConfirmApplicationClose();

        if (dontAskAgain) {
            settings.setValue(KEYS().SYSTEM.ASK_EXIT_CONFIRMATION, false);
        }

        return userSelection == UserSelection::Exit;
    }

    return true;
}
