#include <QtNodes/Version>

#include <catch2/catch_all.hpp>

#include <string>

TEST_CASE("Newer versions compare greater with QTNODES_VERSION_CHECK", "[core][version]")
{
    CHECK(QTNODES_VERSION_CHECK(3, 2, 1) < QTNODES_VERSION_CHECK(3, 2, 2));
    CHECK(QTNODES_VERSION_CHECK(3, 2, 9) < QTNODES_VERSION_CHECK(3, 3, 0));
    CHECK(QTNODES_VERSION_CHECK(3, 9, 9) < QTNODES_VERSION_CHECK(4, 0, 0));
    CHECK(QTNODES_VERSION >= QTNODES_VERSION_CHECK(QTNODES_VERSION_MAJOR, 0, 0));
}
