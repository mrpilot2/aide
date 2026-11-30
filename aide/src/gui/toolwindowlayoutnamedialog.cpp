#include "toolwindowlayoutnamedialog.hpp"

#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

using aide::gui::ToolWindowLayoutNameDialog;

ToolWindowLayoutNameDialog::ToolWindowLayoutNameDialog(QWidget* parent)
    : m_parent{parent}
{}

std::optional<QString> ToolWindowLayoutNameDialog::askForName(
    const QString& title, const QString& initialName, const Validator& validate)
{
    QDialog dialog{m_parent};
    dialog.setWindowTitle(title);

    auto* const layout = new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel(tr("Layout name:"), &dialog));
    auto* const name = new QLineEdit(initialName, &dialog);
    name->setObjectName("aide_layoutName");
    name->selectAll();
    layout->addWidget(name);
    auto* const problem = new QLabel(&dialog);
    problem->setObjectName("aide_layoutNameProblem");
    layout->addWidget(problem);
    auto* const buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);

    const auto check = [&validate, name, problem, buttons] {
        const auto reason = validate(name->text());
        problem->setText(reason);
        buttons->button(QDialogButtonBox::Ok)->setEnabled(reason.isEmpty());
    };
    QObject::connect(name, &QLineEdit::textChanged, &dialog, check);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog,
                     &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog,
                     &QDialog::reject);
    check();

    if (dialog.exec() != QDialog::Accepted) { return {}; }
    return name->text().trimmed();
}
