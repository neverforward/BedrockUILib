#include "gtest/gtest.h"

#include <string>

#include "bul/Route.h"

TEST(Route, ReadsQueryValues) {
    bul::Route route;
    route.query = {{"a", "b"}, {"c", "d"}, {"a", "e"}};

    EXPECT_EQ(route.queryValue("a"), "b"); // the first value wins
    EXPECT_EQ(route.queryValue("c"), "d");
    EXPECT_TRUE(route.hasQuery("c"));
    EXPECT_FALSE(route.hasQuery("missing"));
    EXPECT_FALSE(route.queryValue("missing").has_value());
}

TEST(Route, KeepsAnEmptyValue) {
    bul::Route route;
    route.query = {{"flag", ""}, {"key", ""}};

    EXPECT_TRUE(route.hasQuery("flag"));
    EXPECT_EQ(route.queryValue("flag"), std::string{});
}

TEST(Route, StringifiesForDisplay) {
    bul::Route route;
    route.path    = "path/to/page";
    route.section = "section";
    route.query   = {{"a", "b"}, {"c", "d"}};
    EXPECT_EQ(route.toString(), "path/to/page#section?a=b&c=d");

    bul::Route const noSection{.path = "home", .query = {{"x", "1"}}};
    EXPECT_EQ(noSection.toString(), "home?x=1");

    bul::Route const plain{.path = "home"};
    EXPECT_EQ(plain.toString(), "home");
}

TEST(Route, ComparesEveryField) {
    bul::Route const first{.path = "home", .section = "top", .query = {{"a", "b"}}};
    bul::Route const second{.path = "home", .section = "top", .query = {{"a", "b"}}};
    bul::Route const different{.path = "home", .section = "top", .query = {{"a", "c"}}};

    EXPECT_EQ(first, second);
    EXPECT_NE(first, different);
}
