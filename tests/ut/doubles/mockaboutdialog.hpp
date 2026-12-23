

#ifndef ASIDE_AIDE_WRAPPER_MOCK_ABOUT_DIALOG_HPP
#define ASIDE_AIDE_WRAPPER_MOCK_ABOUT_DIALOG_HPP

#include "about/aideinformation.hpp"
#include "about/aideinformationpresenter.hpp"

namespace aide::test
{
    class MockAboutDialog : public aide::core::AideInformationPresenter
    {
    public:
        void showAboutInformation(const core::AideInformation& info) override;

        [[nodiscard]] const core::AideInformation& getInfo() const;

    private:
        core::AideInformation m_info;
    };
} // namespace aide::test

#endif // ASIDE_AIDE_WRAPPER_MOCK_ABOUT_DIALOG_HPP
