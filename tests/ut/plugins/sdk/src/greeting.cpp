#include <aidetest/greeting.hpp>

QString aidetest::greeting(const QString& name)
{
    return QStringLiteral("Hello %1").arg(name);
}
