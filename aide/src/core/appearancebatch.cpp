#include "aide/appearancebatch.hpp"

#include "aide/appearancemanager.hpp"

using aide::AppearanceBatch;

AppearanceBatch::AppearanceBatch(AppearanceManager& manager)
    : m_manager(manager)
{
    m_manager.beginBatch();
}

AppearanceBatch::~AppearanceBatch()
{
    m_manager.endBatch();
}
