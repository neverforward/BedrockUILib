#include "gtest/gtest.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "FakeCanvas.h"

#include "bul/Theme.h"
#include "bul/Widget.h"

namespace {

[[nodiscard]] bul::Theme testTheme() {
    bul::Theme theme = bul::Theme::neutral();
    theme.fontScale  = 1.f;
    return theme;
}

[[nodiscard]] std::unique_ptr<bul::Label> labelPage(std::string text) {
    return std::make_unique<bul::Label>(std::move(text));
}

/// Drives the router like the host does: one measure and one layout.
void frame(bul::Router& router, bul::test::FakeCanvas& canvas, bul::Theme const& theme, float height = 100.f) {
    router.measure(200.f, theme, canvas);
    router.layout({0.f, 0.f, 200.f, height}, theme, canvas);
}

[[nodiscard]] std::string pageText(bul::Router const& router) {
    bul::Widget* const page = router.currentPage();
    if (page == nullptr) {
        return {};
    }
    if (auto const* label = dynamic_cast<bul::Label const*>(page)) {
        return label->text();
    }
    return {};
}

} // namespace

TEST(Router, ShowsThePageForTheInitialRoute) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Router router;
    router.page("home", [](bul::Route const&) { return labelPage("Home"); });
    router.page("details", [](bul::Route const&) { return labelPage("Details"); });
    ASSERT_TRUE(router.navigate("home"));

    EXPECT_TRUE(router.hasPage("home"));
    EXPECT_FALSE(router.hasPage("missing"));
    EXPECT_EQ(router.paths().size(), 2u);

    frame(router, canvas, theme);
    EXPECT_EQ(router.route().path, "home");
    EXPECT_EQ(pageText(router), "Home");
    ASSERT_EQ(router.children().size(), 1u);
    EXPECT_EQ(router.children()[0], router.currentPage());

    router.paint(canvas, theme);
    EXPECT_FALSE(canvas.texts.empty());
    EXPECT_EQ(canvas.texts.back().value, "Home");
}

TEST(Router, NavigatesOnTheNextFrame) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Router router;
    router.page("home", [](bul::Route const&) { return labelPage("Home"); });
    router.page("details", [](bul::Route const&) { return labelPage("Details"); });

    ASSERT_TRUE(router.navigate("home"));
    frame(router, canvas, theme);
    bul::Widget* const homePage = router.currentPage();

    ASSERT_TRUE(router.navigate("details"));
    EXPECT_EQ(router.route().path, "details");
    // The swap waits for the next measure/layout so a click handler can navigate
    // without its own widget being destroyed under it.
    EXPECT_EQ(router.currentPage(), homePage);
    EXPECT_EQ(pageText(router), "Home");

    frame(router, canvas, theme);
    EXPECT_EQ(pageText(router), "Details");
}

TEST(Router, PageFactorySeesTheQueryAndTheSection) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Router router;
    router.page("settings", [](bul::Route const& route) {
        return labelPage(
            route.queryValue("tab").value_or("none") + "|" + route.queryValue("missing").value_or("-") + "|"
            + route.section
        );
    });
    ASSERT_TRUE(router.navigate("settings", "audio", {{"tab", "2"}}));
    frame(router, canvas, theme);

    EXPECT_EQ(pageText(router), "2|-|audio");
    EXPECT_EQ(router.route().section, "audio");
    EXPECT_EQ(router.route().queryValue("tab"), "2");
}

TEST(Router, UnknownPathKeepsTheCurrentRouteAndPage) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Router router;
    router.page("home", [](bul::Route const&) { return labelPage("Home"); });
    ASSERT_TRUE(router.navigate("home"));
    frame(router, canvas, theme);

    EXPECT_FALSE(router.navigate("no/such/page"));
    EXPECT_EQ(router.route().path, "home");
    frame(router, canvas, theme);
    EXPECT_EQ(pageText(router), "Home");
    EXPECT_EQ(router.currentPage(), router.children()[0]);
}

TEST(Router, FallbackHandlesAnUnknownPath) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Router router;
    router.page("home", [](bul::Route const&) { return labelPage("Home"); });
    router.fallback([](bul::Route const& route) { return labelPage("missing:" + route.path); });
    EXPECT_TRUE(router.hasFallback());

    ASSERT_TRUE(router.navigate("elsewhere", {}, {{"x", "1"}}));
    frame(router, canvas, theme);
    EXPECT_EQ(pageText(router), "missing:elsewhere");
    EXPECT_EQ(router.route().queryValue("x"), "1");
}

TEST(Router, OnRouteChangeFiresWhenThePageIsBuilt) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Router              router;
    std::vector<std::string> seen;
    router.onRouteChange([&seen](bul::Route const& route) { seen.push_back(route.toString()); });
    router.page("a", [](bul::Route const&) { return labelPage("A"); });
    router.page("b", [](bul::Route const&) { return labelPage("B"); });

    ASSERT_TRUE(router.navigate("a"));
    EXPECT_TRUE(seen.empty());
    frame(router, canvas, theme);
    ASSERT_EQ(seen.size(), 1u);
    EXPECT_EQ(seen[0], "a");

    ASSERT_TRUE(router.navigate("b", "top", {{"x", "1"}}));
    frame(router, canvas, theme);
    ASSERT_EQ(seen.size(), 2u);
    EXPECT_EQ(seen[1], "b#top?x=1");
}

TEST(Router, NavigationFromAClickHandlerIsSafeAndAppliesOnTheNextFrame) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Router* nav = nullptr;
    bul::Router  router;
    nav = &router;
    router.page("home", [nav](bul::Route const&) {
        auto page = std::make_unique<bul::Stack>(bul::Stack::Direction::Vertical);
        page->add(std::make_unique<bul::Button>("Go", [nav] { nav->navigate("details"); }));
        return page;
    });
    router.page("details", [](bul::Route const&) { return labelPage("Details"); });

    ASSERT_TRUE(router.navigate("home"));
    frame(router, canvas, theme);
    auto* const stack = dynamic_cast<bul::Stack*>(router.currentPage());
    ASSERT_NE(stack, nullptr);
    ASSERT_EQ(stack->children().size(), 1u);
    auto* const button = dynamic_cast<bul::Button*>(stack->children()[0]);
    ASSERT_NE(button, nullptr);

    // Clicking runs the handler; the page must still be alive while it runs.
    button->notifyClick({1.f, 1.f});
    EXPECT_EQ(router.route().path, "details");

    frame(router, canvas, theme);
    EXPECT_EQ(pageText(router), "Details");
}

TEST(Router, SectionScrollsTheScrollViewAboveTheNamedWidget) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::ScrollView* view = nullptr;
    bul::Router      router;
    router.page("docs", [&view](bul::Route const&) {
        auto scroll = std::make_unique<bul::ScrollView>();
        scroll->viewport(40.f);
        auto content = std::make_unique<bul::Stack>(bul::Stack::Direction::Vertical);
        for (int i = 0; i < 6; ++i) {
            auto line = std::make_unique<bul::Label>("line " + std::to_string(i));
            if (i == 2) {
                line->id("target");
            }
            content->add(std::move(line));
        }
        scroll->content(std::move(content));
        view = scroll.get();
        return scroll;
    });

    ASSERT_TRUE(router.navigate("docs", "target"));
    frame(router, canvas, theme, 40.f);
    ASSERT_NE(view, nullptr);

    // line 2 sits 18 units down (two 9-unit lines), and the content is taller
    // than the viewport, so the view scrolls to bring it to the top.
    EXPECT_GT(view->offset(), 0.f);
    EXPECT_TRUE(view->scrollable());
}

TEST(Router, AcceptsAnAlreadyBuiltRoute) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Router router;
    router.page("home", [](bul::Route const&) { return labelPage("Home"); });

    EXPECT_TRUE(router.navigate(bul::Route{.path = "home"}));
    frame(router, canvas, theme);
    EXPECT_EQ(pageText(router), "Home");
}
