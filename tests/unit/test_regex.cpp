#include <catch2/catch_test_macros.hpp>

#include <what3words/api.hpp>

TEST_CASE("possible address detection supports prefixes and documented separators") {
    REQUIRE(what3words::is_possible_3wa("filled.count.soap"));
    REQUIRE(what3words::is_possible_3wa("///filled.count.soap"));
    REQUIRE(what3words::is_possible_3wa("filled。count。soap"));
    REQUIRE_FALSE(what3words::is_possible_3wa("filled.count"));
    REQUIRE_FALSE(what3words::is_possible_3wa("filled.count.s0ap"));
    REQUIRE_FALSE(what3words::is_possible_3wa("filled..soap"));
}

TEST_CASE("possible address detection handles Vietnamese internal spaces consistently") {
    REQUIRE(what3words::is_possible_3wa("mot hai.ba bon.nam sau"));
    REQUIRE_FALSE(what3words::is_possible_3wa("mot hai.ba.nam sau"));
    REQUIRE_FALSE(what3words::is_possible_3wa(" mot.hai.ba"));
}

TEST_CASE("possible addresses can be found in arbitrary text") {
    const auto results =
        what3words::find_possible_3wa("Meet at filled.count.soap, then travel to index.home.raft.");

    REQUIRE(results.size() == 2);
    REQUIRE(results.at(0) == "filled.count.soap");
    REQUIRE(results.at(1) == "index.home.raft");
}

TEST_CASE("did-you-mean recognises likely alternative delimiters") {
    REQUIRE(what3words::did_you_mean("filled count soap"));
    REQUIRE(what3words::did_you_mean("filled/count/soap"));
    REQUIRE_FALSE(what3words::did_you_mean("filled.count.soap"));
    REQUIRE_FALSE(what3words::did_you_mean("ordinary prose"));
}
