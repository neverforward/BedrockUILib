#include "gtest/gtest.h"

#include <memory>
#include <string>
#include <vector>

#include "FakeCanvas.h"

#include "bul/SpecBuilder.h"
#include "bul/Theme.h"
#include "bul/Widget.h"

namespace {

[[nodiscard]] bul::Theme testTheme() {
    bul::Theme theme = bul::Theme::neutral();
    theme.fontScale  = 1.f;
    return theme;
}

[[nodiscard]] std::unique_ptr<bul::Label> paneLabel(std::string text) {
    return std::make_unique<bul::Label>(std::move(text));
}

[[nodiscard]] bool hasText(bul::test::FakeCanvas const& canvas, std::string_view text) {
    for (auto const& entry : canvas.texts) {
        if (entry.value == text) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bul::test::FakeCanvas::Text const* findText(bul::test::FakeCanvas const& canvas, std::string_view text) {
    for (auto const& entry : canvas.texts) {
        if (entry.value == text) {
            return &entry;
        }
    }
    return nullptr;
}

void addThreeTabs(bul::Tabs& tabs) {
    tabs.pane("user", "User", paneLabel("User pane"));
    tabs.pane("config", "Config", paneLabel("Config pane"));
    tabs.pane("role", "Role", paneLabel("Role pane"));
}

} // namespace

TEST(Tabs, FirstPaneIsActiveAndClickSwitchesWithEvents) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Tabs tabs;
    addThreeTabs(tabs);
    EXPECT_EQ(tabs.active(), "user");
    std::vector<std::string> clicks;
    std::vector<std::string> changes;
    tabs.onTabClick([&](std::string const& name) { clicks.push_back(name); });
    tabs.onTabChange([&](std::string const& name) { changes.push_back(name); });

    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);
    tabs.paint(canvas, theme);
    EXPECT_TRUE(hasText(canvas, "User"));
    EXPECT_TRUE(hasText(canvas, "Config"));
    EXPECT_TRUE(hasText(canvas, "Role"));
    EXPECT_TRUE(hasText(canvas, "User pane"));
    EXPECT_FALSE(hasText(canvas, "Config pane"));

    // Rows are 24 high; User is 52 wide, Config starts at x = 52.
    tabs.activateAt({60.f, 10.f});
    EXPECT_EQ(tabs.active(), "config");
    EXPECT_EQ(clicks, (std::vector<std::string>{"config"}));
    EXPECT_EQ(changes, (std::vector<std::string>{"config"}));

    bul::test::FakeCanvas painted;
    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);
    tabs.paint(painted, theme);
    EXPECT_TRUE(hasText(painted, "Config pane"));
    EXPECT_FALSE(hasText(painted, "User pane"));
    auto const* configText = findText(painted, "Config");
    ASSERT_NE(configText, nullptr);
    EXPECT_EQ(configText->color, theme.accent);
}

TEST(Tabs, DisabledTabIgnoresClicks) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Tabs tabs;
    tabs.pane("a", "A", paneLabel("A pane"));
    tabs.pane("b", "B", paneLabel("B pane"), true);
    int clicks = 0;
    tabs.onTabClick([&](std::string const&) { ++clicks; });
    tabs.layout({0.f, 0.f, 300.f, 100.f}, theme, canvas);

    // A is 6 + 28 = 34 wide; B starts at x = 34.
    tabs.activateAt({40.f, 10.f});
    EXPECT_EQ(tabs.active(), "a");
    EXPECT_EQ(clicks, 0);
}

TEST(Tabs, BeforeLeaveCanBlockSwitching) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Tabs tabs;
    addThreeTabs(tabs);
    int      changes = 0;
    tabs.beforeLeave([](std::string const& next, std::string const& current) { return !(next == "config" && current == "user"); });
    tabs.onTabChange([&](std::string const&) { ++changes; });
    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);

    tabs.activateAt({60.f, 10.f});
    EXPECT_EQ(tabs.active(), "user");
    EXPECT_EQ(changes, 0);

    tabs.beforeLeave({});
    tabs.activateAt({60.f, 10.f});
    EXPECT_EQ(tabs.active(), "config");
    EXPECT_EQ(changes, 1);
}

TEST(Tabs, CardAndBorderCardPaintTheirBoxes) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Tabs card;
    addThreeTabs(card);
    card.type(bul::Tabs::Type::Card);
    card.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);
    card.paint(canvas, theme);
    bool hasPanel = false;
    bool hasBorder = false;
    for (auto const& fill : canvas.fills) {
        if (fill.color == theme.panel) {
            hasPanel = true;
        }
        if (fill.color == theme.panelBorder) {
            hasBorder = true;
        }
    }
    EXPECT_TRUE(hasPanel);
    EXPECT_TRUE(hasBorder);
    EXPECT_TRUE(hasText(canvas, "User pane"));

    bul::test::FakeCanvas bordered;
    bul::Tabs             borderCard;
    addThreeTabs(borderCard);
    borderCard.type(bul::Tabs::Type::BorderCard);
    borderCard.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);
    borderCard.paint(bordered, theme);
    bool hasButton = false;
    for (auto const& fill : bordered.fills) {
        if (fill.color == theme.button) {
            hasButton = true;
        }
    }
    EXPECT_TRUE(hasButton);
    EXPECT_TRUE(hasText(bordered, "User pane"));

    // The outer frame stays visible on every side: no fill may overlap the
    // 1-unit frame ring inside the bounds, whatever the tab position.
    for (auto position : {bul::Tabs::Position::Top, bul::Tabs::Position::Bottom, bul::Tabs::Position::Left,
                          bul::Tabs::Position::Right}) {
        bul::test::FakeCanvas framed;
        bul::Tabs             frameTabs;
        addThreeTabs(frameTabs);
        frameTabs.type(bul::Tabs::Type::BorderCard);
        frameTabs.tabPosition(position);
        frameTabs.layout({0.f, 0.f, 300.f, 160.f}, theme, framed);
        frameTabs.paint(framed, theme);
        bool outerStroke = false;
        for (auto const& stroke : framed.strokes) {
            if (stroke.color == theme.panelBorder && stroke.rect.x == 0.f && stroke.rect.y == 0.f &&
                stroke.rect.width == 300.f && stroke.rect.height == 160.f) {
                outerStroke = true;
            }
        }
        EXPECT_TRUE(outerStroke);
        bool covered = false;
        for (auto const& fill : framed.fills) {
            if (fill.alpha <= 0.f) {
                continue;
            }
            if (fill.rect.x < 1.f || fill.rect.y < 1.f || fill.rect.right() > 299.f || fill.rect.bottom() > 159.f) {
                covered = true;
            }
        }
        EXPECT_FALSE(covered);
    }
}

TEST(Tabs, LeftPositionStacksTabsAndDrawsAVerticalIndicator) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Tabs tabs;
    addThreeTabs(tabs);
    tabs.tabPosition(bul::Tabs::Position::Left);
    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);

    // Header is 64 wide (Config), rows are 24 high.
    tabs.activateAt({10.f, 24.f + 10.f});
    EXPECT_EQ(tabs.active(), "config");

    bul::Tabs      probe;
    addThreeTabs(probe);
    bul::test::FakeCanvas painted;
    probe.tabPosition(bul::Tabs::Position::Left);
    probe.active("config");
    probe.layout({0.f, 0.f, 300.f, 160.f}, theme, painted);
    probe.paint(painted, theme);
    bool indicator = false;
    for (auto const& fill : painted.fills) {
        if (fill.color == theme.accent && fill.rect.width == 2.f && fill.rect.height == 24.f) {
            indicator = true;
        }
    }
    EXPECT_TRUE(indicator);
    auto const* user = findText(painted, "User");
    ASSERT_NE(user, nullptr);
    EXPECT_EQ(user->color, theme.text); // not the active tab
}

TEST(Tabs, EditableAddsATabAndFiresEvents) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Tabs tabs;
    tabs.editable(true);
    tabs.pane("user", "User", paneLabel("User pane"));
    std::vector<std::string> added;
    std::vector<std::string> changes;
    std::vector<std::pair<std::string, bul::Tabs::Edit>> edits;
    tabs.onTabAdd([&](std::string const& name) { added.push_back(name); });
    tabs.onTabChange([&](std::string const& name) { changes.push_back(name); });
    tabs.onEdit([&](std::string const& name, bul::Tabs::Edit edit) { edits.emplace_back(name, edit); });
    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);

    // User is 52 + 13 wide (editable shows its close button), the add button
    // is 38 wide at x = 65.
    tabs.activateAt({70.f, 10.f});
    EXPECT_EQ(tabs.count(), 2u);
    EXPECT_EQ(tabs.active(), "tab-1");
    EXPECT_EQ(added, (std::vector<std::string>{"tab-1"}));
    EXPECT_EQ(changes, (std::vector<std::string>{"tab-1"}));
    ASSERT_EQ(edits.size(), 1u);
    EXPECT_EQ(edits[0].first, "tab-1");
    EXPECT_EQ(edits[0].second, bul::Tabs::Edit::Add);

    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);
    bul::test::FakeCanvas painted;
    tabs.paint(painted, theme);
    EXPECT_TRUE(hasText(painted, "New Tab"));
}

TEST(Tabs, CloseButtonRemovesTheTabAndSelectsTheNextOne) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Tabs tabs;
    addThreeTabs(tabs);
    tabs.closable(true);
    std::vector<std::string> removed;
    std::vector<std::string> changes;
    tabs.onTabRemove([&](std::string const& name) { removed.push_back(name); });
    tabs.onTabChange([&](std::string const& name) { changes.push_back(name); });
    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);

    // User tab: label 24 + padding 28 + close gap/width 9 = 61 wide. Its close
    // centre is (44, 12).
    tabs.activateAt({44.f, 12.f});
    EXPECT_EQ(tabs.count(), 2u);
    EXPECT_EQ(tabs.active(), "config");
    EXPECT_EQ(removed, (std::vector<std::string>{"user"}));
    EXPECT_EQ(changes, (std::vector<std::string>{"config"}));

    // Programmatic removal of the active tab picks its neighbour too.
    tabs.remove("config");
    EXPECT_EQ(tabs.count(), 1u);
    EXPECT_EQ(tabs.active(), "role");
    EXPECT_EQ(removed, (std::vector<std::string>{"user", "config"}));
}

TEST(Tabs, PerTabClosableShowsOnlyThatCloseButton) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Tabs tabs;
    addThreeTabs(tabs);
    tabs.tabClosable("config", true);
    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);

    // User is 52 wide, Config with a close icon is 36 + 28 + 9 = 73 wide;
    // content width = 36 + 3 + 6 = 45, starting at 52 + (73 - 45)/2 = 66;
    // close x = 66 + 36 + 3 = 105, centre (108, 12).
    tabs.activateAt({108.f, 12.f});
    EXPECT_EQ(tabs.count(), 2u);
    EXPECT_EQ(tabs.active(), "user");

    // Clicking where User's close would be (closable is off there) switches tab
    // or keeps it active without removing anything.
    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);
    tabs.activateAt({44.f, 12.f});
    EXPECT_EQ(tabs.active(), "user");
    EXPECT_EQ(tabs.count(), 2u);
}

TEST(Tabs, StretchSharesTheHeaderWidth) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Tabs tabs;
    addThreeTabs(tabs);
    tabs.stretch(true);
    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);

    // Three tabs share 300 → 100 each; Config is the second.
    tabs.activateAt({160.f, 10.f});
    EXPECT_EQ(tabs.active(), "config");
    tabs.activateAt({40.f, 10.f});
    EXPECT_EQ(tabs.active(), "user");
}

TEST(Tabs, HoverClearsWhenPointerLeavesForPaneContent) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Tabs tabs;
    addThreeTabs(tabs);
    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);

    // Config starts at x = 52 and is 64 wide; hovering it accents its label.
    tabs.notifyHover(true);
    tabs.setPointer({70.f, 10.f});
    bul::test::FakeCanvas hovered;
    tabs.paint(hovered, theme);
    auto const* hoverTitle = findText(hovered, "Config");
    ASSERT_NE(hoverTitle, nullptr);
    EXPECT_EQ(hoverTitle->color, theme.accent);

    // Moving onto a Label in the active pane drops hover without setPointer.
    tabs.notifyHover(false);
    bul::test::FakeCanvas left;
    tabs.paint(left, theme);
    auto const* leftTitle = findText(left, "Config");
    ASSERT_NE(leftTitle, nullptr);
    EXPECT_EQ(leftTitle->color, theme.text);
}

TEST(Tabs, DefaultValueAndProgrammaticActiveDoNotFireChange) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Tabs tabs;
    tabs.defaultValue("second");
    tabs.pane("first", "First", paneLabel("First pane"));
    tabs.pane("second", "Second", paneLabel("Second pane"));
    EXPECT_EQ(tabs.active(), "second");

    int changes = 0;
    tabs.onTabChange([&](std::string const&) { ++changes; });
    tabs.active("first");
    EXPECT_EQ(tabs.active(), "first");
    EXPECT_EQ(changes, 0);
    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);
    bul::test::FakeCanvas painted;
    tabs.paint(painted, theme);
    EXPECT_TRUE(hasText(painted, "First pane"));
}

TEST(Tabs, KeyboardNavigationSkipsDisabledTabs) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Tabs tabs;
    tabs.pane("a", "A", paneLabel("A pane"));
    tabs.pane("b", "B", paneLabel("B pane"), true);
    tabs.pane("c", "C", paneLabel("C pane"));
    std::vector<std::string> changes;
    tabs.onTabChange([&](std::string const& name) { changes.push_back(name); });
    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);
    EXPECT_TRUE(tabs.focusable());
    EXPECT_TRUE(tabs.interactive());

    EXPECT_TRUE(tabs.key({bul::Key::Right, false, false}));
    EXPECT_EQ(tabs.active(), "c");
    EXPECT_TRUE(tabs.key({bul::Key::Home, false, false}));
    EXPECT_EQ(tabs.active(), "a");
    EXPECT_TRUE(tabs.key({bul::Key::End, false, false}));
    EXPECT_EQ(tabs.active(), "c");
    EXPECT_EQ(changes, (std::vector<std::string>{"c", "a", "c"}));
}

TEST(Tabs, LazyPaneIsCreatedOnFirstActivation) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    int created = 0;
    bul::Tabs tabs;
    tabs.pane("a", "A", paneLabel("A pane"));
    bul::Tabs::Pane lazy;
    lazy.name    = "lazy";
    lazy.label   = "Lazy";
    lazy.lazy    = true;
    lazy.factory = [&] {
        ++created;
        return paneLabel("Lazy content");
    };
    tabs.pane(std::move(lazy));
    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);
    EXPECT_EQ(created, 0);

    // A is 34 wide, Lazy starts at x = 34.
    tabs.activateAt({40.f, 10.f});
    EXPECT_EQ(created, 1);
    EXPECT_EQ(tabs.active(), "lazy");
    tabs.layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);
    bul::test::FakeCanvas painted;
    tabs.paint(painted, theme);
    EXPECT_TRUE(hasText(painted, "Lazy content"));
}

TEST(Tabs, HitTestForwardsContentAndBuilderBuildsTabs) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::spec::Builder ui;
    ui.tabs([](bul::Tabs& tabs) {
        tabs.type(bul::Tabs::Type::Card);
        tabs.pane("one", "One", paneLabel("First"));
        tabs.pane("two", "Two", paneLabel("Second"));
    });
    auto tree = ui.build();
    ASSERT_EQ(tree->children().size(), 1u);
    auto* tabs = dynamic_cast<bul::Tabs*>(tree->children()[0]);
    ASSERT_NE(tabs, nullptr);
    EXPECT_EQ(tabs->type(), bul::Tabs::Type::Card);
    EXPECT_EQ(tabs->count(), 2u);
    EXPECT_EQ(tabs->active(), "one");

    tabs->layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);
    // Content area is below the 24-unit header; the active pane's Label is hit.
    bul::Widget* hit = tabs->hitTest({20.f, 50.f});
    ASSERT_NE(hit, nullptr);
    EXPECT_NE(dynamic_cast<bul::Label*>(hit), nullptr);
    // The header itself belongs to the Tabs.
    EXPECT_EQ(tabs->hitTest({10.f, 10.f}), tabs);
    ASSERT_EQ(tabs->children().size(), 1u);
}
