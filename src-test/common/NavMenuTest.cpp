#include "gtest/gtest.h"

#include <chrono>
#include <string>
#include <thread>
#include <vector>

#include "FakeCanvas.h"

#include "bul/Spec.h"
#include "bul/SpecBuilder.h"
#include "bul/Theme.h"
#include "bul/Widget.h"

namespace {

[[nodiscard]] bul::Theme testTheme() {
    bul::Theme theme = bul::Theme::neutral();
    theme.fontScale  = 1.f;
    return theme;
}

/// FakeCanvas measures one code point at 6 units at scale 1.
[[nodiscard]] float textW(std::string_view text) noexcept {
    return static_cast<float>(text.size()) * 6.f;
}

[[nodiscard]] bul::NavMenuItem leaf(std::string index, std::string title, bool disabled = false) {
    bul::NavMenuItem item;
    item.index    = std::move(index);
    item.title    = std::move(title);
    item.disabled = disabled;
    return item;
}

[[nodiscard]] bool hasText(bul::test::FakeCanvas const& canvas, std::string_view value) {
    for (auto const& entry : canvas.texts) {
        if (entry.value == value) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bul::test::FakeCanvas::Text const* findText(bul::test::FakeCanvas const& canvas, std::string_view value) {
    for (auto const& entry : canvas.texts) {
        if (entry.value == value) {
            return &entry;
        }
    }
    return nullptr;
}

} // namespace

TEST(NavMenu, VerticalSelectsALeafAndFiresSelect) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::NavMenu menu;
    menu.item("home", "Home");
    menu.item("about", "About");
    menu.active("home");
    int                            selects = 0;
    std::string                    lastIndex;
    std::vector<std::string>       lastPath;
    menu.onSelect([&](std::string const& index, std::vector<std::string> const& path) {
        ++selects;
        lastIndex = index;
        lastPath  = path;
    });
    menu.layout({0.f, 0.f, 160.f, 200.f}, theme, canvas);

    EXPECT_EQ(menu.measure(500.f, theme, canvas).height, 48.f); // two 24-unit rows
    menu.activateAt({10.f, 36.f});                             // second row
    EXPECT_EQ(selects, 1);
    EXPECT_EQ(lastIndex, "about");
    EXPECT_EQ(lastPath, (std::vector<std::string>{"about"}));
    EXPECT_EQ(menu.active(), "about");

    menu.layout({0.f, 0.f, 160.f, 200.f}, theme, canvas); // rows pick up the new active item
    menu.paint(canvas, theme);
    auto const* about = findText(canvas, "About");
    ASSERT_NE(about, nullptr);
    EXPECT_EQ(about->color, theme.accent);
}

TEST(NavMenu, VerticalSubmenuTogglesInlineOnClick) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::NavMenu menu;
    bul::NavMenuItem work;
    work.index    = "work";
    work.title    = "Work";
    work.children = {leaf("w1", "One"), leaf("w2", "Two")};
    menu.item(work);

    std::vector<std::string> opens;
    std::vector<std::string> closes;
    menu.onOpen([&](std::string const& index, std::vector<std::string> const&) { opens.push_back(index); });
    menu.onClose([&](std::string const& index, std::vector<std::string> const&) { closes.push_back(index); });
    std::string selectIndex;
    menu.onSelect([&](std::string const& index, std::vector<std::string> const&) { selectIndex = index; });

    menu.layout({0.f, 0.f, 160.f, 200.f}, theme, canvas);
    EXPECT_EQ(menu.measure(500.f, theme, canvas).height, 24.f); // closed: just the submenu row

    menu.activateAt({10.f, 12.f}); // the submenu row toggles open
    EXPECT_EQ(opens, (std::vector<std::string>{"work"}));
    EXPECT_TRUE(menu.opened() == (std::vector<std::string>{"work"}));
    EXPECT_EQ(menu.measure(500.f, theme, canvas).height, 72.f); // three rows

    menu.layout({0.f, 0.f, 160.f, 200.f}, theme, canvas);
    menu.activateAt({10.f, 60.f}); // the second child row (24 + 24 + 12)
    EXPECT_EQ(selectIndex, "w2");

    menu.activateAt({10.f, 12.f}); // toggle closed again
    EXPECT_EQ(closes, (std::vector<std::string>{"work"}));
    EXPECT_TRUE(menu.opened().empty());
}

TEST(NavMenu, VerticalGroupHeaderIsNotSelectable) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::NavMenu menu;
    menu.group("Group", {leaf("g1", "Item one")});
    int selects = 0;
    menu.onSelect([&](std::string const&, std::vector<std::string> const&) { ++selects; });

    menu.layout({0.f, 0.f, 160.f, 200.f}, theme, canvas);
    EXPECT_EQ(menu.measure(500.f, theme, canvas).height, 44.f); // 20 header + 24 item

    menu.activateAt({10.f, 10.f}); // group header
    EXPECT_EQ(selects, 0);
    menu.activateAt({10.f, 32.f}); // the item under it
    EXPECT_EQ(selects, 1);
    EXPECT_EQ(menu.active(), "g1");
}

TEST(NavMenu, OpenCloseMethodsAndUniqueOpened) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::NavMenu menu;
    bul::NavMenuItem first;
    first.index    = "s1";
    first.title    = "First";
    first.children = {leaf("a", "A")};
    bul::NavMenuItem second;
    second.index    = "s2";
    second.title    = "Second";
    second.children = {leaf("b", "B")};
    menu.item(first);
    menu.item(second);
    menu.uniqueOpened(true);

    std::vector<std::string> opens;
    std::vector<std::string> closes;
    menu.onOpen([&](std::string const& index, std::vector<std::string> const&) { opens.push_back(index); });
    menu.onClose([&](std::string const& index, std::vector<std::string> const&) { closes.push_back(index); });

    menu.open("s1");
    EXPECT_TRUE(menu.opened() == (std::vector<std::string>{"s1"}));
    EXPECT_EQ(opens, (std::vector<std::string>{"s1"}));

    menu.open("s2"); // unique-opened closes s1 first
    EXPECT_TRUE(menu.opened() == (std::vector<std::string>{"s2"}));
    EXPECT_EQ(closes, (std::vector<std::string>{"s1"}));
    EXPECT_EQ(opens, (std::vector<std::string>{"s1", "s2"}));

    menu.close("s2");
    EXPECT_TRUE(menu.opened().empty());
    EXPECT_EQ(closes, (std::vector<std::string>{"s1", "s2"}));

    menu.open("missing"); // no such submenu
    EXPECT_TRUE(menu.opened().empty());
}

TEST(NavMenu, OpenedOptionShowsSubmenuChildren) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::NavMenu menu;
    bul::NavMenuItem work;
    work.index    = "work";
    work.title    = "Work";
    work.children = {leaf("w1", "One"), leaf("w2", "Two")};
    menu.item(work);
    menu.opened({"work"});
    menu.layout({0.f, 0.f, 160.f, 200.f}, theme, canvas);

    menu.paint(canvas, theme);
    EXPECT_TRUE(hasText(canvas, "One"));
    EXPECT_TRUE(hasText(canvas, "Two"));
    // Children are indented: One starts right of Work.
    auto const* workText = findText(canvas, "Work");
    auto const* oneText  = findText(canvas, "One");
    ASSERT_NE(workText, nullptr);
    ASSERT_NE(oneText, nullptr);
    EXPECT_GT(oneText->topLeft.x, workText->topLeft.x);
}

TEST(NavMenu, HorizontalLeafClickSelects) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::NavMenu menu;
    menu.mode(bul::NavMenu::Mode::Horizontal);
    menu.item("home", "Home");
    menu.item("about", "About");
    std::string              selectIndex;
    std::vector<std::string> selectPath;
    menu.onSelect([&](std::string const& index, std::vector<std::string> const& path) {
        selectIndex = index;
        selectPath  = path;
    });

    float const homeW = 2.f * 14.f + textW("Home");
    EXPECT_EQ(menu.measure(500.f, theme, canvas).width, homeW + 2.f * 14.f + textW("About"));
    menu.layout({0.f, 0.f, 300.f, 24.f}, theme, canvas);

    menu.activateAt({homeW * 0.5f, 12.f});
    EXPECT_EQ(selectIndex, "home");
    EXPECT_EQ(selectPath, (std::vector<std::string>{"home"}));

    menu.layout({0.f, 0.f, 300.f, 24.f}, theme, canvas); // rows pick up the new active item
    menu.paint(canvas, theme);
    // The selected horizontal row is underlined in the active colour.
    bool underline = false;
    for (auto const& fill : canvas.fills) {
        if (fill.color == theme.accent && fill.rect.height == 2.f) {
            underline = true;
        }
    }
    EXPECT_TRUE(underline);
}

TEST(NavMenu, HorizontalSubmenuHoverOpensANestedPopup) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::NavMenu menu;
    menu.mode(bul::NavMenu::Mode::Horizontal);
    menu.trigger(bul::NavMenu::Trigger::Hover);
    menu.hideDelay(0.f); // immediate close keeps this test deterministic
    bul::NavMenuItem work;
    work.index = "work";
    work.title = "Work";
    bul::NavMenuItem more;
    more.index    = "more";
    more.title    = "More";
    more.children = {leaf("deep", "Deep")};
    work.children = {leaf("w1", "One"), more};
    menu.item(work);

    std::vector<std::string> opens;
    menu.onOpen([&](std::string const& index, std::vector<std::string> const&) { opens.push_back(index); });
    std::string              selectIndex;
    std::vector<std::string> selectPath;
    menu.onSelect([&](std::string const& index, std::vector<std::string> const& path) {
        selectIndex = index;
        selectPath  = path;
    });

    menu.layout({0.f, 0.f, 300.f, 24.f}, theme, canvas);
    std::vector<bul::Widget*> overlays;
    menu.collectOverlays(overlays);
    EXPECT_TRUE(overlays.empty());

    // Hovering the top-level submenu opens its popup.
    menu.setPointer({10.f, 12.f});
    EXPECT_EQ(opens, (std::vector<std::string>{"work"}));
    menu.layout({0.f, 0.f, 300.f, 24.f}, theme, canvas);
    menu.collectOverlays(overlays);
    ASSERT_EQ(overlays.size(), 1u);
    EXPECT_EQ(menu.overlayHitTest({2.f, 2.f}), &menu);
    {
        bul::test::FakeCanvas popupCanvas;
        menu.paintOverlayContent(popupCanvas, theme);
        EXPECT_TRUE(hasText(popupCanvas, "One"));
        EXPECT_TRUE(hasText(popupCanvas, "More"));
    }

    // Hovering the "More" row in the first popup opens a nested popup to its right.
    // Popup rows start at 26 + 4: "One" at 30..54, "More" at 54..78.
    menu.setPointer({5.f, 66.f});
    EXPECT_EQ(opens, (std::vector<std::string>{"work", "more"}));
    menu.layout({0.f, 0.f, 300.f, 24.f}, theme, canvas);
    {
        bul::test::FakeCanvas popupCanvas;
        menu.paintOverlayContent(popupCanvas, theme);
        EXPECT_TRUE(hasText(popupCanvas, "Deep"));
    }

    // Moving the pointer away closes every popup.
    menu.setPointer({250.f, 5.f});
    menu.layout({0.f, 0.f, 300.f, 24.f}, theme, canvas);
    overlays.clear();
    menu.collectOverlays(overlays);
    EXPECT_TRUE(overlays.empty());
    EXPECT_EQ(menu.overlayHitTest({2.f, 2.f}), nullptr);

    // Open again and click a leaf in the popup.
    menu.setPointer({10.f, 12.f});
    menu.layout({0.f, 0.f, 300.f, 24.f}, theme, canvas);
    menu.activateAt({5.f, 42.f}); // "One" row in the first popup
    EXPECT_EQ(selectIndex, "w1");
    EXPECT_EQ(selectPath, (std::vector<std::string>{"work", "w1"}));
    overlays.clear();
    menu.collectOverlays(overlays);
    EXPECT_TRUE(overlays.empty());
}

TEST(NavMenu, HoverPopupsWaitHideDelayBeforeClosing) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::NavMenu menu;
    menu.mode(bul::NavMenu::Mode::Horizontal);
    menu.trigger(bul::NavMenu::Trigger::Hover);
    menu.hideDelay(0.05f);
    bul::NavMenuItem work;
    work.index    = "work";
    work.title    = "Work";
    work.children = {leaf("w1", "One")};
    menu.item(work);

    menu.layout({0.f, 0.f, 300.f, 24.f}, theme, canvas);
    menu.setPointer({10.f, 12.f}); // opens at once
    menu.layout({0.f, 0.f, 300.f, 24.f}, theme, canvas);
    ASSERT_EQ(menu.overlayHitTest({2.f, 2.f}), &menu);

    // The pointer crosses the two-unit gap between the item and its popup: the
    // popup must stay open for the hide delay so the pointer can reach it.
    menu.setPointer({30.f, 25.f});
    menu.layout({0.f, 0.f, 300.f, 24.f}, theme, canvas);
    std::vector<bul::Widget*> overlays;
    menu.collectOverlays(overlays);
    ASSERT_EQ(overlays.size(), 1u);

    // Once the delay has passed, the next sample closes it.
    std::this_thread::sleep_for(std::chrono::milliseconds(70));
    menu.setPointer({30.f, 25.f});
    menu.layout({0.f, 0.f, 300.f, 24.f}, theme, canvas);
    overlays.clear();
    menu.collectOverlays(overlays);
    EXPECT_TRUE(overlays.empty());
}

TEST(NavMenu, HorizontalTriggerClickOpensOnClickAndClosesOutside) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::NavMenu menu;
    menu.mode(bul::NavMenu::Mode::Horizontal);
    menu.trigger(bul::NavMenu::Trigger::Click);
    bul::NavMenuItem work;
    work.index    = "work";
    work.title    = "Work";
    work.children = {leaf("w1", "One")};
    menu.item(work);

    menu.layout({0.f, 0.f, 300.f, 24.f}, theme, canvas);
    menu.setPointer({10.f, 12.f}); // hover does nothing in click mode
    std::vector<bul::Widget*> overlays;
    menu.collectOverlays(overlays);
    EXPECT_TRUE(overlays.empty());

    menu.activateAt({10.f, 12.f}); // click opens
    menu.layout({0.f, 0.f, 300.f, 24.f}, theme, canvas);
    menu.collectOverlays(overlays);
    ASSERT_EQ(overlays.size(), 1u);

    // A click outside closes the popup (the host calls activateAt for that).
    menu.activateAt({250.f, 200.f});
    menu.layout({0.f, 0.f, 300.f, 24.f}, theme, canvas);
    overlays.clear();
    menu.collectOverlays(overlays);
    EXPECT_TRUE(overlays.empty());
}

TEST(NavMenu, CollapsedVerticalUsesGlyphsAndOpensSubmenuPopups) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::NavMenu menu;
    menu.collapse(true);
    bul::NavMenuItem settings;
    settings.index    = "s";
    settings.title    = "Settings";
    settings.icon     = "S";
    settings.children = {leaf("c", "Child")};
    menu.item("home", "Home", "H");
    menu.item(settings);
    std::string selectIndex;
    menu.onSelect([&](std::string const& index, std::vector<std::string> const&) { selectIndex = index; });

    EXPECT_EQ(menu.measure(500.f, theme, canvas).width, 36.f);
    menu.layout({0.f, 0.f, 36.f, 200.f}, theme, canvas);

    // Collapsed rows are 28 high and show the icon glyph, not the title.
    menu.paint(canvas, theme);
    EXPECT_TRUE(hasText(canvas, "H"));
    EXPECT_TRUE(hasText(canvas, "S"));
    EXPECT_FALSE(hasText(canvas, "Settings"));

    // Clicking the submenu opens its popup to the right of the collapsed menu.
    menu.activateAt({10.f, 28.f + 14.f});
    menu.layout({0.f, 0.f, 36.f, 200.f}, theme, canvas);
    bul::test::FakeCanvas popupCanvas;
    menu.paintOverlayContent(popupCanvas, theme);
    EXPECT_TRUE(hasText(popupCanvas, "Child"));

    menu.activateAt({42.f, 38.f}); // inside the popup's first row (popup at 38, row y 32..56)
    EXPECT_EQ(selectIndex, "c");
}

TEST(NavMenu, DisabledItemIgnoresClicks) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::NavMenu menu;
    menu.item("off", "Disabled", {}, true);
    menu.item("on", "Enabled");
    int selects = 0;
    menu.onSelect([&](std::string const&, std::vector<std::string> const&) { ++selects; });

    menu.layout({0.f, 0.f, 160.f, 200.f}, theme, canvas);
    menu.activateAt({10.f, 12.f});
    EXPECT_EQ(selects, 0);
    EXPECT_TRUE(menu.active().empty());

    menu.activateAt({10.f, 36.f});
    EXPECT_EQ(selects, 1);
    EXPECT_EQ(menu.active(), "on");
}

TEST(NavMenu, ColourOverridesApplyToBackgroundAndText) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::NavMenu menu;
    menu.item("a", "Alpha");
    menu.item("b", "Beta");
    menu.active("b");
    bul::Rgba const background = bul::Rgba::fromRgb(0x112233);
    bul::Rgba const normal     = bul::Rgba::fromRgb(0xAABBCC);
    bul::Rgba const active     = bul::Rgba::fromRgb(0xDDEEFF);
    menu.background(background);
    menu.textColor(normal);
    menu.activeTextColor(active);

    menu.layout({0.f, 0.f, 160.f, 200.f}, theme, canvas);
    menu.paint(canvas, theme);

    bool backgroundFill = false;
    for (auto const& fill : canvas.fills) {
        if (fill.color == background) {
            backgroundFill = true;
        }
    }
    EXPECT_TRUE(backgroundFill);
    auto const* alpha = findText(canvas, "Alpha");
    auto const* beta  = findText(canvas, "Beta");
    ASSERT_NE(alpha, nullptr);
    ASSERT_NE(beta, nullptr);
    EXPECT_EQ(alpha->color, normal);
    EXPECT_EQ(beta->color, active);
}

TEST(NavMenu, SpecAndBuilderBuildTheMenu) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::NavMenuItem group;
    group.title    = "Group";
    group.children = {leaf("g1", "One")};
    bul::spec::NavMenu node;
    node.mode         = bul::NavMenu::Mode::Horizontal;
    node.uniqueOpened = true;
    node.trigger      = bul::NavMenu::Trigger::Click;
    node.active       = "home";
    node.items        = {leaf("home", "Home"), group};

    auto built = bul::spec::build(node);
    auto* menu = dynamic_cast<bul::NavMenu*>(built.get());
    ASSERT_NE(menu, nullptr);
    EXPECT_EQ(menu->mode(), bul::NavMenu::Mode::Horizontal);
    EXPECT_TRUE(menu->uniqueOpened());
    EXPECT_EQ(menu->trigger(), bul::NavMenu::Trigger::Click);
    EXPECT_EQ(menu->active(), "home");
    float const expectedWidth = 2.f * 14.f + textW("Home") + 2.f * 14.f + textW("One");
    EXPECT_EQ(menu->measure(500.f, theme, canvas).width, expectedWidth);

    bul::spec::Builder ui;
    ui.navMenu([](bul::NavMenu& value) {
        value.item("x", "X");
        value.collapse(true);
    });
    auto tree = ui.build();
    ASSERT_EQ(tree->children().size(), 1u);
    auto* fromBuilder = dynamic_cast<bul::NavMenu*>(tree->children()[0]);
    ASSERT_NE(fromBuilder, nullptr);
    EXPECT_TRUE(fromBuilder->collapse());
    EXPECT_EQ(fromBuilder->measure(500.f, theme, canvas).height, 28.f);
}
