#include <chrono>

#include <catch2/catch_test_macros.hpp>

#include <QTest>

#include "deferredsave.hpp"

using aide::core::DeferredSave;

namespace
{
    constexpr std::chrono::milliseconds SHORT_DELAY{10};

    struct CountedSave
    {
        int saves{0};
        DeferredSave save{[this] { ++saves; }, SHORT_DELAY};

        [[nodiscard]] bool waitForSaves(int expected) const
        {
            return QTest::qWaitFor(
                [this, expected] { return saves == expected; });
        }
    };
} // namespace

TEST_CASE("A deferred save without a request doesn't save when flushed")
{
    CountedSave counted;

    counted.save.flush();

    REQUIRE_FALSE(counted.save.isPending());
    REQUIRE(counted.saves == 0);
}

TEST_CASE("A deferred save saves once after its delay")
{
    CountedSave counted;

    counted.save.request();

    REQUIRE(counted.save.isPending());
    REQUIRE(counted.saves == 0);
    REQUIRE(counted.waitForSaves(1));
    REQUIRE_FALSE(counted.save.isPending());
}

TEST_CASE("A deferred save saves a burst of requests once")
{
    CountedSave counted;

    counted.save.request();
    counted.save.request();
    counted.save.request();

    REQUIRE(counted.waitForSaves(1));
    QTest::qWait(static_cast<int>(SHORT_DELAY.count()) * 2);
    REQUIRE(counted.saves == 1);
}

TEST_CASE("A deferred save saves a pending request at once when flushed")
{
    CountedSave counted;

    counted.save.request();
    counted.save.flush();

    REQUIRE(counted.saves == 1);
    REQUIRE_FALSE(counted.save.isPending());

    counted.save.flush();
    REQUIRE(counted.saves == 1);
}
