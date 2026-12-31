/*
 * NOTE: this file is required for CI systems that do not have QLinguistTools
 * installed. This is for example the case on lgtm.com
 */

#include <utility>

#include "applicationtranslator.hpp"

using aide::gui::ApplicationTranslator;

ApplicationTranslator::ApplicationTranslator(LoggerPtr loggerInterface)
    : logger{std::move(loggerInterface)}
{}

std::set<std::string> ApplicationTranslator::getAvailableTranslations() const
{
    return {};
}

void ApplicationTranslator::addAdditionalTranslationFilePath(
    [[maybe_unused]] const QDir& path, [[maybe_unused]] const QString& fileName)
{}

void ApplicationTranslator::installTranslations(
    [[maybe_unused]] const QDir& path, [[maybe_unused]] const QString& fileName)
{}

void ApplicationTranslator::removeTranslations(
    [[maybe_unused]] const QDir& path, [[maybe_unused]] const QString& fileName)
{}
