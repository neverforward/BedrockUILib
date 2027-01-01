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

[[nodiscard]] std::unique_ptr<bul::Label> bodyLabel(std::string text) {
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

[[nodiscard]] int countFills(bul::test::FakeCanvas const& canvas, bul::Rgba color) {
    int count = 0;
    for (auto const& fill : canvas.fills) {
        if (fill.color == color) {
            ++count;
        }
    }
    return count;
}

void addThreeCollapse(bul::Collapse& collapse) {
    collapse.item("a", "Alpha", bodyLabel("Body A"));
    collapse.item("b", "Beta", bodyLabel("Body B"));
    collapse.item("c", "Gamma", bodyLabel("Body C"));
}

} // namespace

TEST(Collapse, FirstHeaderClickExpandsAndFiresChange) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Collapse collapse;
    addThreeCollapse(collapse);
    EXPECT_EQ(collapse.count(), 3u);
    EXPECT_TRUE(collapse.activeNames().empty());
    EXPECT_FALSE(collapse.isActive("a"));

    std::vector<std::vector<std::string>> changes;
    collapse.onChange([&](std::vector<std::string> const& names) { changes.push_back(names); });

    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    collapse.activateAt({20.f, 12.f});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"a"}));
    EXPECT_TRUE(collapse.isActive("a"));
    EXPECT_FALSE(collapse.isActive("b"));
    ASSERT_EQ(changes.size(), 1u);
    EXPECT_EQ(changes[0], (std::vector<std::string>{"a"}));

    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    bul::test::FakeCanvas painted;
    collapse.paint(painted, theme);
    EXPECT_TRUE(hasText(painted, "Body A"));
    EXPECT_FALSE(hasText(painted, "Body B"));
    EXPECT_TRUE(hasText(painted, "Alpha"));
}

TEST(Collapse, MultipleItemsToggleIndependently) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Collapse collapse;
    addThreeCollapse(collapse);
    std::vector<std::vector<std::string>> changes;
    collapse.onChange([&](std::vector<std::string> const& names) { changes.push_back(names); });

    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    collapse.activateAt({20.f, 12.f});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"a"}));

    // Item a is 24 + 9 + 8 tall now, so header b sits at y = 41.
    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    collapse.activateAt({20.f, 50.f});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"a", "b"}));

    // Collapsing a keeps b open.
    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    collapse.activateAt({20.f, 12.f});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"b"}));

    ASSERT_EQ(changes.size(), 3u);
    EXPECT_EQ(changes[0], (std::vector<std::string>{"a"}));
    EXPECT_EQ(changes[1], (std::vector<std::string>{"a", "b"}));
    EXPECT_EQ(changes[2], (std::vector<std::string>{"b"}));
}

TEST(Collapse, AccordionKeepsOneItemOpen) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Collapse collapse;
    addThreeCollapse(collapse);
    collapse.accordion(true);
    EXPECT_TRUE(collapse.accordion());

    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    collapse.activateAt({20.f, 12.f});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"a"}));

    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    collapse.activateAt({20.f, 50.f});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"b"}));

    // Clicking the open header again closes it.
    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    collapse.activateAt({20.f, 36.f});
    EXPECT_TRUE(collapse.activeNames().empty());
}

TEST(Collapse, DisabledItemIgnoresClicks) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Collapse collapse;
    collapse.item("a", "Alpha", bodyLabel("Body A"), true);
    collapse.item("b", "Beta", bodyLabel("Body B"));
    int changes = 0;
    collapse.onChange([&](std::vector<std::string> const&) { ++changes; });

    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    collapse.activateAt({20.f, 12.f});
    EXPECT_TRUE(collapse.activeNames().empty());
    EXPECT_EQ(changes, 0);

    // Header b sits right below the disabled, collapsed header a.
    collapse.activateAt({20.f, 36.f});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"b"}));
    EXPECT_EQ(changes, 1);
}

TEST(Collapse, BeforeCollapseCanBlockChange) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Collapse collapse;
    collapse.item("a", "Alpha", bodyLabel("Body A"));
    collapse.item("b", "Beta", bodyLabel("Body B"));
    int calls = 0;
    collapse.beforeCollapse([&](std::vector<std::string> const& next, std::vector<std::string> const& current) {
        ++calls;
        EXPECT_TRUE(current.empty());
        return next.empty() || next[0] != "b";
    });
    int changes = 0;
    collapse.onChange([&](std::vector<std::string> const&) { ++changes; });

    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    collapse.activateAt({20.f, 36.f});
    EXPECT_EQ(calls, 1);
    EXPECT_TRUE(collapse.activeNames().empty());
    EXPECT_EQ(changes, 0);

    collapse.beforeCollapse({});
    collapse.activateAt({20.f, 36.f});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"b"}));
    EXPECT_EQ(changes, 1);
}

TEST(Collapse, ProgrammaticActiveNamesDoNotFireChange) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Collapse collapse;
    addThreeCollapse(collapse);
    int changes = 0;
    collapse.onChange([&](std::vector<std::string> const&) { ++changes; });

    collapse.activeNames({"b"});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"b"}));
    EXPECT_TRUE(collapse.isActive("b"));
    EXPECT_EQ(changes, 0);

    collapse.setActiveNames({"a", "c"});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"a", "c"}));
    EXPECT_TRUE(collapse.isActive("a"));
    EXPECT_TRUE(collapse.isActive("c"));
    EXPECT_EQ(changes, 0);

    // Duplicate names collapse to one, and unknown names are reported as inactive.
    collapse.activeNames({"a", "a", "missing"});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"a", "missing"}));
    EXPECT_TRUE(collapse.isActive("a"));
    EXPECT_FALSE(collapse.isActive("missing"));

    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    bul::test::FakeCanvas painted;
    collapse.paint(painted, theme);
    EXPECT_TRUE(hasText(painted, "Body A"));
    EXPECT_FALSE(hasText(painted, "Body B"));
}

TEST(Collapse, AccordionTrimsProgrammaticNames) {
    bul::Collapse collapse;
    collapse.accordion(true);
    collapse.activeNames({"a", "b", "c"});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"a"}));

    collapse.activeNames({"b", "c"});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"b"}));

    // Names set before the items are added still apply once they arrive.
    bul::Collapse early;
    early.activeNames({"second"});
    early.item("first", "First", bodyLabel("First body"));
    early.item("second", "Second", bodyLabel("Second body"));
    EXPECT_TRUE(early.isActive("second"));
    EXPECT_FALSE(early.isActive("first"));
}

TEST(Collapse, PaintDrawsTitlesAndCustomIcon) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Collapse collapse;
    collapse.item("a", "Alpha", bodyLabel("Body A"));
    collapse.item("b", "Beta", bodyLabel("Body B"));
    collapse.title("a", "Renamed");
    collapse.icon("a", "+");
    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    collapse.paint(canvas, theme);

    EXPECT_TRUE(hasText(canvas, "Renamed"));
    EXPECT_FALSE(hasText(canvas, "Alpha"));
    EXPECT_TRUE(hasText(canvas, "Beta"));
    EXPECT_TRUE(hasText(canvas, "+"));
    auto const* title = findText(canvas, "Renamed");
    ASSERT_NE(title, nullptr);
    EXPECT_FLOAT_EQ(title->topLeft.x, 12.f); // icon on the right, title starts at the left padding
    EXPECT_FLOAT_EQ(title->topLeft.y, 7.5f); // vertically centred in the 24-unit header

    // With the expand icon on the left the title moves right of the icon slot.
    bul::test::FakeCanvas leftCanvas;
    bul::Collapse         left;
    left.expandIconPosition(bul::Collapse::IconPosition::Left);
    EXPECT_EQ(left.expandIconPosition(), bul::Collapse::IconPosition::Left);
    left.item("a", "Alpha", bodyLabel("Body A"));
    left.layout({0.f, 0.f, 300.f, 200.f}, theme, leftCanvas);
    left.paint(leftCanvas, theme);
    auto const* leftTitle = findText(leftCanvas, "Alpha");
    ASSERT_NE(leftTitle, nullptr);
    EXPECT_FLOAT_EQ(leftTitle->topLeft.x, 12.f + 7.f + 8.f);
}

TEST(Collapse, ContentIsMountedOnlyWhileExpanded) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Collapse collapse;
    collapse.item("a", "Alpha", bodyLabel("Panel body"));
    collapse.item("b", "Beta", bodyLabel("Beta body"));
    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    EXPECT_TRUE(collapse.children().empty());

    collapse.activateAt({20.f, 12.f});
    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    ASSERT_EQ(collapse.children().size(), 1u);
    auto* body = dynamic_cast<bul::Label*>(collapse.children()[0]);
    ASSERT_NE(body, nullptr);
    EXPECT_EQ(body->parent(), &collapse);
    EXPECT_EQ(body->text(), "Panel body");
    EXPECT_FLOAT_EQ(body->bounds().x, 12.f);
    EXPECT_FLOAT_EQ(body->bounds().y, 24.f);
    EXPECT_FLOAT_EQ(body->bounds().width, 300.f - 24.f);
    EXPECT_FLOAT_EQ(body->bounds().height, 9.f);

    // The header belongs to the Collapse; the expanded body forwards hit tests.
    EXPECT_EQ(collapse.hitTest({20.f, 12.f}), &collapse);
    EXPECT_EQ(collapse.hitTest({20.f, 28.f}), body);

    // Collapsing detaches the content widget from the tree.
    collapse.activateAt({20.f, 12.f});
    EXPECT_TRUE(collapse.children().empty());
    EXPECT_EQ(body->parent(), nullptr);
}

TEST(Collapse, MeasureGrowsWhenExpanded) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Collapse collapse;
    collapse.item("a", "One", bodyLabel("Long body text"));
    collapse.item("b", "Two");
    bul::Size const closed = collapse.measure(300.f, theme, canvas);
    EXPECT_FLOAT_EQ(closed.height, 48.f);
    EXPECT_FLOAT_EQ(closed.width, 12.f + 7.f + 8.f + 18.f + 12.f);

    collapse.activeNames({"a"});
    bul::Size const open = collapse.measure(300.f, theme, canvas);
    EXPECT_FLOAT_EQ(open.height, 48.f + 9.f + 8.f);
    // "Long body text" is 14 * 6 = 84 wide; plus both 12-unit side paddings.
    EXPECT_FLOAT_EQ(open.width, 84.f + 24.f);

    collapse.layout({0.f, 0.f, open.width, open.height}, theme, canvas);
    bul::test::FakeCanvas painted;
    collapse.paint(painted, theme);
    EXPECT_TRUE(hasText(painted, "Long body text"));
    EXPECT_TRUE(hasText(painted, "One"));
    EXPECT_TRUE(hasText(painted, "Two"));
}

TEST(Collapse, KeyboardNavigationSkipsDisabledItems) {
    bul::Collapse collapse;
    collapse.item("a", "Alpha", bodyLabel("Body A"));
    collapse.item("b", "Beta", bodyLabel("Body B"), true);
    collapse.item("c", "Gamma", bodyLabel("Body C"));
    int changes = 0;
    collapse.onChange([&](std::vector<std::string> const&) { ++changes; });

    EXPECT_TRUE(collapse.focusable());
    EXPECT_TRUE(collapse.interactive());
    collapse.setFocused(true);

    // Focus starts on the first enabled header (Alpha).
    EXPECT_TRUE(collapse.key({bul::Key::Space, false, false}));
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"a"}));

    // Down skips the disabled Beta and lands on Gamma.
    EXPECT_TRUE(collapse.key({bul::Key::Down, false, false}));
    EXPECT_TRUE(collapse.key({bul::Key::Enter, false, false}));
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"a", "c"}));

    EXPECT_TRUE(collapse.key({bul::Key::Home, false, false}));
    EXPECT_TRUE(collapse.key({bul::Key::Space, false, false}));
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"c"}));

    EXPECT_TRUE(collapse.key({bul::Key::End, false, false}));
    EXPECT_TRUE(collapse.key({bul::Key::Up, false, false})); // skips Beta back to Alpha
    EXPECT_TRUE(collapse.key({bul::Key::Enter, false, false}));
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"c", "a"}));
    EXPECT_EQ(changes, 4);

    collapse.setFocused(false);
    EXPECT_FALSE(collapse.key({bul::Key::Space, false, false}));
}

TEST(Collapse, RemoveDropsTheActiveName) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Collapse collapse;
    addThreeCollapse(collapse);
    collapse.activeNames({"a", "b"});
    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    ASSERT_EQ(collapse.children().size(), 2u);

    collapse.remove("a");
    EXPECT_EQ(collapse.count(), 2u);
    EXPECT_FALSE(collapse.isActive("a"));
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"b"}));
    EXPECT_EQ(collapse.children().size(), 1u);

    collapse.remove("missing");
    EXPECT_EQ(collapse.count(), 2u);
}

TEST(Collapse, ClickingAHeaderDoesNotLeaveAStuckFocusHighlight) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Collapse collapse;
    addThreeCollapse(collapse);
    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);

    // The host focuses the widget on mouse down and then delivers the click.
    collapse.notifyHover(true);
    collapse.setPointer({20.f, 12.f});
    collapse.setFocused(true);
    collapse.activateAt({20.f, 12.f});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"a"}));

    // Moving onto the expanded body's Label only sends hover off; the first
    // header must not keep a focus highlight either.
    collapse.notifyHover(false);
    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    bul::test::FakeCanvas painted;
    collapse.paint(painted, theme);
    EXPECT_EQ(countFills(painted, theme.button), 0);

    // A second click moves keyboard focus to the clicked header (Beta, whose
    // header starts below the expanded Alpha item at y = 41).
    collapse.activateAt({20.f, 50.f});
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"a", "b"}));
    EXPECT_TRUE(collapse.key({bul::Key::Space, false, false})); // toggles the clicked Beta
    EXPECT_EQ(collapse.activeNames(), (std::vector<std::string>{"a"}));

    // Keyboard use reveals the focus highlight on the focused header.
    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    bul::test::FakeCanvas keyboard;
    collapse.paint(keyboard, theme);
    EXPECT_EQ(countFills(keyboard, theme.button), 1);
}

TEST(Collapse, HoverHighlightsEnabledHeadersOnly) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Collapse collapse;
    collapse.item("a", "Alpha", bodyLabel("Body A"));
    collapse.item("b", "Beta", bodyLabel("Body B"), true);
    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);

    collapse.paint(canvas, theme);
    EXPECT_EQ(countFills(canvas, theme.button), 0);

    // Pointer over the enabled header fills it with the button surface.
    bul::test::FakeCanvas hovered;
    collapse.setPointer({20.f, 12.f});
    collapse.paint(hovered, theme);
    EXPECT_EQ(countFills(hovered, theme.button), 1);

    // Disabled headers ignore the pointer.
    bul::test::FakeCanvas disabledHover;
    collapse.setPointer({20.f, 36.f});
    collapse.paint(disabledHover, theme);
    EXPECT_EQ(countFills(disabledHover, theme.button), 0);

    // Moving onto a Label inside the expanded body makes the host drop hover
    // without another setPointer call; the stale header highlight must clear.
    collapse.activeNames({"a"});
    collapse.layout({0.f, 0.f, 300.f, 200.f}, theme, canvas);
    collapse.setPointer({20.f, 12.f});
    collapse.notifyHover(true);
    bul::test::FakeCanvas stillHovered;
    collapse.paint(stillHovered, theme);
    EXPECT_EQ(countFills(stillHovered, theme.button), 1);
    collapse.notifyHover(false);
    bul::test::FakeCanvas leftHover;
    collapse.paint(leftHover, theme);
    EXPECT_EQ(countFills(leftHover, theme.button), 0);
}

TEST(Collapse, HitTestAndBuilderBuildCollapse) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::spec::Builder ui;
    ui.collapse([](bul::Collapse& collapse) {
        collapse.item("one", "One", bodyLabel("First"));
        collapse.item("two", "Two", bodyLabel("Second"));
        collapse.activeNames({"one"});
    });
    auto tree = ui.build();
    ASSERT_EQ(tree->children().size(), 1u);
    auto* collapse = dynamic_cast<bul::Collapse*>(tree->children()[0]);
    ASSERT_NE(collapse, nullptr);
    EXPECT_EQ(collapse->typeName(), "Collapse");
    EXPECT_EQ(collapse->count(), 2u);
    EXPECT_TRUE(collapse->isActive("one"));

    collapse->layout({0.f, 0.f, 300.f, 160.f}, theme, canvas);
    EXPECT_EQ(collapse->hitTest({20.f, 12.f}), collapse);
    bul::Widget* hit = collapse->hitTest({20.f, 30.f});
    ASSERT_NE(hit, nullptr);
    EXPECT_NE(dynamic_cast<bul::Label*>(hit), nullptr);
    EXPECT_EQ(collapse->hitTest({400.f, 12.f}), nullptr);
}
