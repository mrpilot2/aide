#include "deferredsave.hpp"

#include <utility>

#include <QCoreApplication>

using aide::core::DeferredSave;

DeferredSave::DeferredSave(Save save, std::chrono::milliseconds delay)
    : m_save{std::move(save)}
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(delay);
    QObject::connect(&m_timer, &QTimer::timeout, &m_timer,
                     [this] { m_save(); });
    if (auto* app = QCoreApplication::instance(); app != nullptr) {
        QObject::connect(app, &QCoreApplication::aboutToQuit, &m_timer,
                         [this] { flush(); });
    }
}

void DeferredSave::request()
{
    m_timer.start();
}

void DeferredSave::flush()
{
    if (!m_timer.isActive()) { return; }
    m_timer.stop();
    m_save();
}

bool DeferredSave::isPending() const
{
    return m_timer.isActive();
}
