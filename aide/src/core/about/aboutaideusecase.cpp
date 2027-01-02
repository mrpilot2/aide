
#include "aboutaideusecase.hpp"

#include <utility>

#include <QFile>

#include <aide/githubrepository.hpp>

#include "aideinformation.hpp"
#include "aideinformationbuilder.hpp"

using aide::core::AboutAideUseCase;

// Forces the aide_licenses.qrc resource object (compiled into AideCore) to be
// linked and self-registered even in a static build. Declared at global
// scope: the generated symbol is not namespaced.
extern int qInitResources_aide_licenses();

namespace
{
    constexpr auto LICENSES_RESOURCE{":/aide/licenses.html"};
} // namespace

AboutAideUseCase::AboutAideUseCase(AideInformationPresenterWeakPtr presenter,
                                   LoggerPtr logger)
    : m_presenter{std::move(presenter)}
    , m_logger{std::move(logger)}
{}

void AboutAideUseCase::showAboutAideInformation() const
{
    AideInformation info = AideInformationBuilder::buildCurrent();

    info.whatsNewUrl = std::string(constants::GITHUB_REPO_URL) +
                       "/releases/tag/v" + info.versionInfo;

    info.thirdPartyLicensesHtml = getThirdPartyLicenses();

    if (!m_presenter.expired()) {
        const auto sharedPtr{m_presenter.lock()};
        sharedPtr->showAboutInformation(info);
    }
}

std::string AboutAideUseCase::getThirdPartyLicenses() const
{
    qInitResources_aide_licenses();

    QFile file{QString(LICENSES_RESOURCE)};
    if (!file.open(QIODevice::ReadOnly)) {
        m_logger->error("Could not open the embedded third-party licenses {}",
                        LICENSES_RESOURCE);
        return {};
    }

    return file.readAll().toStdString();
}
