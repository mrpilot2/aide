#include <utility>

#include <catch2/catch_test_macros.hpp>

#include <aide/registration.hpp>
#include <type_traits>

using aide::Registration;

namespace
{
    // A Registration that counts how often it was undone.
    Registration counting(int& undone)
    {
        return Registration{[&undone] {
            ++undone;
        }};
    }
} // namespace

static_assert(!std::is_copy_constructible_v<Registration>);
static_assert(!std::is_copy_assignable_v<Registration>);
static_assert(std::is_nothrow_move_constructible_v<Registration>);

TEST_CASE("A Registration is undone when it is destroyed", "[Registration]")
{
    int undone{0};
    {
        const auto registration = counting(undone);
        REQUIRE(registration.isActive());
        REQUIRE(undone == 0);
    }

    REQUIRE(undone == 1);
}

TEST_CASE("A moved Registration is undone once, by its new owner",
          "[Registration]")
{
    int undone{0};
    {
        auto first = counting(undone);
        const Registration second{std::move(first)};
        // The test checks the moved-from Registration on purpose.
        // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
        REQUIRE_FALSE(first.isActive()); // cppcheck-suppress accessMoved
        REQUIRE(second.isActive());
    }

    REQUIRE(undone == 1);
}

TEST_CASE("Assigning to a Registration undoes the one it held",
          "[Registration]")
{
    int undoneFirst{0};
    int undoneSecond{0};
    auto registration = counting(undoneFirst);

    // Overwriting it undoes it, which the test checks.
    // cppcheck-suppress redundantInitialization
    registration = counting(undoneSecond);

    REQUIRE(undoneFirst == 1);
    REQUIRE(undoneSecond == 0);
    REQUIRE(registration.isActive());
}

TEST_CASE("A reset Registration is undone at once and only once",
          "[Registration]")
{
    int undone{0};
    {
        auto registration = counting(undone);

        registration.reset();

        REQUIRE(undone == 1);
        REQUIRE_FALSE(registration.isActive());
    }

    REQUIRE(undone == 1);
}

TEST_CASE("An empty Registration undoes nothing", "[Registration]")
{
    Registration registration;

    REQUIRE_FALSE(registration.isActive());
    registration.reset();
}
