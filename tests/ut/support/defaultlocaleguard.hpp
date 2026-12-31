#ifndef AIDE_DEFAULT_LOCALE_GUARD_HPP
#define AIDE_DEFAULT_LOCALE_GUARD_HPP

#include <QLocale>

namespace aide::test
{
    /// Restores the default QLocale, which a test may change with
    /// QLocale::setDefault(), when destroyed.
    class DefaultLocaleGuard
    {
    public:
        DefaultLocaleGuard() = default;

        ~DefaultLocaleGuard() { QLocale::setDefault(m_previous); }

        DefaultLocaleGuard(const DefaultLocaleGuard&)            = delete;
        DefaultLocaleGuard& operator=(const DefaultLocaleGuard&) = delete;
        DefaultLocaleGuard(DefaultLocaleGuard&&)                 = delete;
        DefaultLocaleGuard& operator=(DefaultLocaleGuard&&)      = delete;

    private:
        QLocale m_previous;
    };
} // namespace aide::test

#endif // AIDE_DEFAULT_LOCALE_GUARD_HPP
