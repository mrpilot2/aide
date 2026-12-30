#include "crashrecoverydialog.hpp"

#include <utility>

#include <QDialogButtonBox>
#include <QGroupBox>
#include <QGuiApplication>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

using aide::CrashDecision;
using aide::CrashSuspect;
using aide::PluginEntryPoint;
using aide::gui::CrashRecoveryDialog;

CrashRecoveryDialog::CrashRecoveryDialog(
    const std::vector<CrashSuspect>& suspects, std::function<void()> showHelp,
    QWidget* parent)
    : QDialog{parent}
{
    setWindowTitle(tr("Plugin Crash"));
    auto* const layout = new QVBoxLayout(this);
    auto* const intro =
        new QLabel(tr("%1 closed unexpectedly while it was running the code "
                      "of a plugin. Choose what to do before the plugins "
                      "start:")
                       .arg(QGuiApplication::applicationDisplayName()),
                   this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    for (const auto& suspect : suspects) {
        addSuspect(suspect);
    }

    auto* const buttons = new QDialogButtonBox(QDialogButtonBox::Ok, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Continue"));
    if (showHelp) {
        buttons->addButton(QDialogButtonBox::Help);
        connect(buttons, &QDialogButtonBox::helpRequested, this,
                std::move(showHelp));
    }
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    layout->addWidget(buttons);
}

namespace
{
    QString whileText(PluginEntryPoint entryPoint)
    {
        switch (entryPoint) {
        case PluginEntryPoint::Load:
            return CrashRecoveryDialog::tr("While loading it");
        case PluginEntryPoint::Start:
            return CrashRecoveryDialog::tr("While starting it");
        case PluginEntryPoint::CannotStopQuery:
            return CrashRecoveryDialog::tr("While asking whether it can stop");
        case PluginEntryPoint::Stop:
            return CrashRecoveryDialog::tr("While stopping it");
        }
        return {};
    }
} // namespace

void CrashRecoveryDialog::addSuspect(const CrashSuspect& suspect)
{
    auto* const box = new QGroupBox(
        //: The name and version of a plugin.
        tr("%1 %2").arg(suspect.name, suspect.version.toString()), this);
    box->setObjectName(QStringLiteral("aide_crashSuspect_") +
                       suspect.id.value());
    auto* const layout = new QVBoxLayout(box);
    layout->addWidget(new QLabel(
        tr("%1, %2").arg(whileText(suspect.entryPoint),
                         QLocale{}.toString(suspect.time.toLocalTime(),
                                            QLocale::ShortFormat)),
        box));

    Choice choice;
    if (suspect.required) {
        auto* const note = new QLabel(
            tr("The application requires this plugin, so it can't be "
               "disabled."),
            box);
        note->setWordWrap(true);
        layout->addWidget(note);
    } else {
        choice.disable = new QRadioButton(tr("Disable"), box);
        choice.disable->setObjectName(QStringLiteral("aide_disable"));
        layout->addWidget(choice.disable);
    }
    choice.skip = new QRadioButton(tr("Skip this time"), box);
    choice.skip->setObjectName(QStringLiteral("aide_skip"));
    layout->addWidget(choice.skip);
    auto* const keep = new QRadioButton(tr("Keep enabled"), box);
    keep->setObjectName(QStringLiteral("aide_keep"));
    layout->addWidget(keep);

    (choice.disable != nullptr ? choice.disable : choice.skip)
        ->setChecked(true);
    m_choices.push_back(choice);
    this->layout()->addWidget(box);
}

std::vector<CrashDecision> CrashRecoveryDialog::decisions() const
{
    std::vector<CrashDecision> result;
    result.reserve(m_choices.size());
    for (const auto& choice : m_choices) {
        if (choice.disable != nullptr && choice.disable->isChecked()) {
            result.push_back(CrashDecision::Disable);
        } else if (choice.skip->isChecked()) {
            result.push_back(CrashDecision::SkipThisTime);
        } else {
            result.push_back(CrashDecision::KeepEnabled);
        }
    }
    return result;
}

std::vector<CrashDecision> CrashRecoveryDialog::ask(
    const std::vector<CrashSuspect>& suspects, std::function<void()> showHelp,
    QWidget* parent)
{
    CrashRecoveryDialog dialog{suspects, std::move(showHelp), parent};
    dialog.exec();
    return dialog.decisions();
}
