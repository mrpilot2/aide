

#ifndef AIDE_ABOUT_AIDE_DIALOG_HPP
#define AIDE_ABOUT_AIDE_DIALOG_HPP

#include <memory>

#include <QDialog>

#include "about/aideinformation.hpp"
#include "about/aideinformationpresenter.hpp"

namespace Ui
{
    class AboutAideDialog;
} // namespace Ui

class QWidget;

namespace aide::gui
{
    class AboutAideDialog
        : public QDialog
        , public core::AideInformationPresenter
    {
        Q_OBJECT
    public:
        explicit AboutAideDialog(QWidget* parent = nullptr);

        ~AboutAideDialog() override;

        AboutAideDialog(const AboutAideDialog&)            = delete;
        AboutAideDialog& operator=(const AboutAideDialog&) = delete;
        AboutAideDialog(AboutAideDialog&&)                 = delete;
        AboutAideDialog& operator=(AboutAideDialog&&)      = delete;

        void showAboutInformation(const core::AideInformation& info) override;

        void copySystemInfoToClipBoard() const;

    private slots:
        static void whatsNewHovered(const QString& text);

        void onThirdPartyLibrariesLinkClicked() const;

    private:
        std::unique_ptr<Ui::AboutAideDialog> m_ui;

        core::AideInformation m_info;
    };
} // namespace aide::gui

#endif // AIDE_ABOUT_AIDE_DIALOG_HPP
