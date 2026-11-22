

#include "thirdpartylicensesdialog.hpp"

#include "ui_thirdpartylicensesdialog.h"

using aide::gui::ThirdPartyLicensesDialog;

ThirdPartyLicensesDialog::ThirdPartyLicensesDialog(QWidget* parent)
    : QDialog(parent)
    , m_ui{std::make_unique<Ui::ThirdPartyLicensesDialog>()}
{
    m_ui->setupUi(this);
    m_ui->textBrowser->setOpenExternalLinks(true);
    // Its window-coloured background comes from aIDE's application style
    // sheet, which targets this object name.
    m_ui->textBrowser->setObjectName("aideThirdPartyLicensesText");
}

ThirdPartyLicensesDialog::~ThirdPartyLicensesDialog() = default;

void ThirdPartyLicensesDialog::setLicensesText(const QString& text) const
{
    m_ui->textBrowser->setText(text);
    m_ui->textBrowser->adjustSize();
}
