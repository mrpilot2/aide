#ifndef AIDE_REGISTRATION_HPP
#define AIDE_REGISTRATION_HPP

#include <functional>
#include <utility>

namespace aide
{
    /**
     * @brief Something a Plugin added to a Service, such as a file importer,
     * that is undone when the handle is destroyed.
     *
     * The recommended return type of a registry Service's functions, e.g.
     * `Registration addImporter(ImporterInterface&)`. A Plugin keeps it as
     * a member, so it is undone at the latest when the Plugin object is
     * destroyed, and nothing calls into a stopped Plugin.
     *
     * Move-only; a default-constructed or moved-from Registration undoes
     * nothing.
     */
    class [[nodiscard]] Registration
    {
    public:
        Registration() = default;

        /// @param undo undoes the registration; must not throw.
        explicit Registration(std::function<void()> undo)
            : m_undo{std::move(undo)}
        {}

        ~Registration() { reset(); }

        Registration(const Registration&)            = delete;
        Registration& operator=(const Registration&) = delete;

        Registration(Registration&& other) noexcept
            : m_undo{std::exchange(other.m_undo, nullptr)}
        {}

        /// Undoes this registration, then takes over @p other's.
        Registration& operator=(Registration&& other) noexcept
        {
            if (this != &other) {
                reset();
                m_undo = std::exchange(other.m_undo, nullptr);
            }
            return *this;
        }

        /// Undoes the registration now, if it wasn't undone yet.
        // The empty check rules out std::bad_function_call, which libc++'s
        // clang-tidy run still reports; undo itself must not throw.
        // NOLINTNEXTLINE(bugprone-exception-escape)
        void reset() noexcept
        {
            if (auto undo = std::exchange(m_undo, nullptr)) { undo(); }
        }

        /// Whether there is a registration left to undo.
        [[nodiscard]] bool isActive() const { return m_undo != nullptr; }

    private:
        std::function<void()> m_undo;
    };
} // namespace aide

#endif // AIDE_REGISTRATION_HPP
