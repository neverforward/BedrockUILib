#include "gtest/gtest.h"

#include <chrono>
#include <string>
#include <thread>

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

TEST(Tooltip, DelegatesMeasureLayoutAndPaintingToTheTrigger) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto       button = std::make_unique<bul::Button>("Hover me");
    bul::Button* raw = button.get();
    bul::Tooltip tip{std::move(button)};
    tip.content("Tip");
    tip.layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);

    EXPECT_EQ(tip.measure(1000.f, theme, canvas).width, raw->measure(1000.f, theme, canvas).width);
    EXPECT_EQ(raw->bounds(), tip.bounds());
    EXPECT_EQ(tip.hitTest({110.f, 110.f}), &tip);

    tip.paint(canvas, theme);
    EXPECT_TRUE(hasText(canvas, "Hover me"));
}

TEST(Tooltip, ForwardsClicksToTheTrigger) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    int clicks = 0;
    bul::Tooltip tip(std::make_unique<bul::Button>("Click me", [&] { ++clicks; }));
    tip.layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);
    EXPECT_TRUE(tip.interactive());

    tip.activateAt({110.f, 110.f});
    EXPECT_EQ(clicks, 1);
}

TEST(Tooltip, DefaultsMatchTheOptions) {
    bul::Tooltip tip(std::make_unique<bul::Label>("Trigger"));
    EXPECT_EQ(tip.contentText(), "");
    EXPECT_EQ(tip.effect(), bul::Tooltip::Effect::Dark);
    EXPECT_EQ(tip.placement(), bul::Tooltip::Placement::Bottom);
    EXPECT_FALSE(tip.disabled());
    EXPECT_FLOAT_EQ(tip.offset(), 0.f);
    EXPECT_TRUE(tip.showArrow());
    EXPECT_FLOAT_EQ(tip.openDelay(), 0.f);
    EXPECT_FLOAT_EQ(tip.hideAfter(), 0.f);
    EXPECT_TRUE(tip.enterable());
    EXPECT_FALSE(tip.manual());
    EXPECT_FALSE(tip.visible());

    tip.content("Tip");
    tip.effect(bul::Tooltip::Effect::Light);
    tip.placement(bul::Tooltip::Placement::TopStart);
    tip.offset(4.f);
    tip.showArrow(false);
    tip.openDelay(0.2f);
    tip.hideAfter(1.5f);
    tip.enterable(false);
    tip.manual(true);
    EXPECT_EQ(tip.contentText(), "Tip");
    EXPECT_EQ(tip.effect(), bul::Tooltip::Effect::Light);
    EXPECT_EQ(tip.placement(), bul::Tooltip::Placement::TopStart);
    EXPECT_FLOAT_EQ(tip.offset(), 4.f);
    EXPECT_FALSE(tip.showArrow());
    EXPECT_FLOAT_EQ(tip.openDelay(), 0.2f);
    EXPECT_FLOAT_EQ(tip.hideAfter(), 1.5f);
    EXPECT_FALSE(tip.enterable());
    EXPECT_TRUE(tip.manual());
}

TEST(Tooltip, PlacesTheBubbleForEveryPlacement) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto makeTip = [&](bul::Tooltip::Placement placement) {
        auto tip = std::make_unique<bul::Tooltip>(std::make_unique<bul::Label>("Trigger"));
        tip->content("Tip"); // 3 characters: bubble 34 wide, 21 high (9 line + 12 pad)
        tip->placement(placement);
        tip->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);
        return tip;
    };

    // Anchor: (100, 100, 60, 24); bubble: 34 x 21; gap 6.
    {
        auto const tip = makeTip(bul::Tooltip::Placement::Bottom);
        EXPECT_EQ(tip->bubbleRect(), (bul::Rect{113.f, 130.f, 34.f, 21.f}));
    }
    {
        auto const tip = makeTip(bul::Tooltip::Placement::BottomStart);
        EXPECT_EQ(tip->bubbleRect(), (bul::Rect{100.f, 130.f, 34.f, 21.f}));
    }
    {
        auto const tip = makeTip(bul::Tooltip::Placement::BottomEnd);
        EXPECT_EQ(tip->bubbleRect(), (bul::Rect{126.f, 130.f, 34.f, 21.f}));
    }
    {
        auto const tip = makeTip(bul::Tooltip::Placement::Top);
        EXPECT_EQ(tip->bubbleRect(), (bul::Rect{113.f, 73.f, 34.f, 21.f}));
    }
    {
        auto const tip = makeTip(bul::Tooltip::Placement::TopStart);
        EXPECT_EQ(tip->bubbleRect(), (bul::Rect{100.f, 73.f, 34.f, 21.f}));
    }
    {
        auto const tip = makeTip(bul::Tooltip::Placement::TopEnd);
        EXPECT_EQ(tip->bubbleRect(), (bul::Rect{126.f, 73.f, 34.f, 21.f}));
    }
    {
        auto const tip = makeTip(bul::Tooltip::Placement::Left);
        EXPECT_EQ(tip->bubbleRect(), (bul::Rect{60.f, 101.5f, 34.f, 21.f}));
    }
    {
        auto const tip = makeTip(bul::Tooltip::Placement::Right);
        EXPECT_EQ(tip->bubbleRect(), (bul::Rect{166.f, 101.5f, 34.f, 21.f}));
    }
    {
        auto const tip = makeTip(bul::Tooltip::Placement::LeftStart);
        EXPECT_EQ(tip->bubbleRect(), (bul::Rect{60.f, 100.f, 34.f, 21.f}));
    }
    {
        auto const tip = makeTip(bul::Tooltip::Placement::RightEnd);
        EXPECT_EQ(tip->bubbleRect(), (bul::Rect{166.f, 103.f, 34.f, 21.f}));
    }
    {
        // Offset moves the bubble further from the trigger.
        auto tip = std::make_unique<bul::Tooltip>(std::make_unique<bul::Label>("Trigger"));
        tip->content("Tip");
        tip->placement(bul::Tooltip::Placement::Bottom);
        tip->offset(4.f);
        tip->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);
        EXPECT_EQ(tip->bubbleRect().y, 134.f);
    }
}

TEST(Tooltip, ArrowSitsOnTheBubbleSideFacingTheTrigger) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto tip = std::make_unique<bul::Tooltip>(std::make_unique<bul::Label>("Trigger"));
    tip->content("Tip");
    tip->placement(bul::Tooltip::Placement::Bottom);
    tip->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);
    bul::Rect const arrow = tip->arrowRect();
    EXPECT_EQ(arrow.width, 7.f);
    EXPECT_EQ(arrow.height, 5.f);
    EXPECT_EQ(arrow.bottom(), tip->bubbleRect().y); // points up at the trigger
    EXPECT_EQ(arrow.x + arrow.width / 2.f, tip->bubbleRect().x + tip->bubbleRect().width / 2.f);

    tip->placement(bul::Tooltip::Placement::Top);
    tip->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);
    EXPECT_EQ(tip->arrowRect().y, tip->bubbleRect().bottom()); // points down

    tip->placement(bul::Tooltip::Placement::Left);
    tip->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);
    EXPECT_EQ(tip->arrowRect().x, tip->bubbleRect().right());

    tip->placement(bul::Tooltip::Placement::Right);
    tip->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);
    EXPECT_EQ(tip->arrowRect().right(), tip->bubbleRect().x);

    tip->showArrow(false);
    tip->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);
    EXPECT_EQ(tip->arrowRect().width, 0.f);
}

TEST(Tooltip, HoverShowsTheBubbleAndLeavingHidesIt) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto tip = std::make_unique<bul::Tooltip>(std::make_unique<bul::Label>("Trigger"));
    tip->content("Tip");
    tip->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);
    std::vector<bul::Widget*> overlays;
    tip->collectOverlays(overlays);
    EXPECT_TRUE(overlays.empty());

    tip->notifyHover(true);
    tip->setPointer({130.f, 112.f});
    EXPECT_TRUE(tip->visible());
    overlays.clear();
    tip->collectOverlays(overlays);
    ASSERT_EQ(overlays.size(), 1u);

    // The bubble is painted above the window in the dark effect by default.
    bul::test::FakeCanvas painted;
    tip->paintOverlayContent(painted, theme);
    auto const* text = findText(painted, "Tip");
    ASSERT_NE(text, nullptr);
    EXPECT_EQ(text->color, (bul::Rgba{1.f, 1.f, 1.f, 1.f}));
    bool background = false;
    for (auto const& fill : painted.fills) {
        if (fill.color == bul::Rgba::fromRgb(0x303133)) {
            background = true;
        }
    }
    EXPECT_TRUE(background);

    // The bubble claims the pointer when enterable (the default).
    EXPECT_EQ(tip->overlayHitTest({120.f, 140.f}), tip.get());

    tip->notifyHover(false);
    EXPECT_FALSE(tip->visible());
    overlays.clear();
    tip->collectOverlays(overlays);
    EXPECT_TRUE(overlays.empty());
}

TEST(Tooltip, EnterableControlsWhetherTheBubbleClaimsThePointer) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto tip = std::make_unique<bul::Tooltip>(std::make_unique<bul::Label>("Trigger"));
    tip->content("Tip");
    tip->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);
    tip->notifyHover(true);
    tip->setPointer({130.f, 112.f});
    ASSERT_TRUE(tip->visible());
    EXPECT_EQ(tip->overlayHitTest({120.f, 140.f}), tip.get()); // inside the bubble

    tip->enterable(false);
    EXPECT_EQ(tip->overlayHitTest({120.f, 140.f}), nullptr);
    // Still painted as an overlay even though it no longer claims the pointer.
    std::vector<bul::Widget*> overlays;
    tip->collectOverlays(overlays);
    ASSERT_EQ(overlays.size(), 1u);
}

TEST(Tooltip, LightEffectUsesDarkTextOnWhite) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto tip = std::make_unique<bul::Tooltip>(std::make_unique<bul::Label>("Trigger"));
    tip->content("Tip");
    tip->effect(bul::Tooltip::Effect::Light);
    tip->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);
    tip->notifyHover(true);
    tip->setPointer({130.f, 112.f});

    bul::test::FakeCanvas painted;
    tip->paintOverlayContent(painted, theme);
    auto const* text = findText(painted, "Tip");
    ASSERT_NE(text, nullptr);
    EXPECT_EQ(text->color, bul::Rgba::fromRgb(0x303133));
    bool background = false;
    for (auto const& fill : painted.fills) {
        if (fill.color == bul::Rgba::fromRgb(0xFFFFFF)) {
            background = true;
        }
    }
    EXPECT_TRUE(background);
}

TEST(Tooltip, OpenDelayWaitsBeforeShowing) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto tip = std::make_unique<bul::Tooltip>(std::make_unique<bul::Label>("Trigger"));
    tip->content("Tip");
    tip->openDelay(0.05f);
    tip->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);

    tip->notifyHover(true);
    tip->setPointer({130.f, 112.f});
    EXPECT_FALSE(tip->visible());

    std::this_thread::sleep_for(std::chrono::milliseconds(70));
    tip->setPointer({130.f, 112.f});
    EXPECT_TRUE(tip->visible());
}

TEST(Tooltip, HideAfterHidesOnceAndWaitsForThePointerToReturn) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto tip = std::make_unique<bul::Tooltip>(std::make_unique<bul::Label>("Trigger"));
    tip->content("Tip");
    tip->hideAfter(0.05f);
    tip->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);

    tip->notifyHover(true);
    tip->setPointer({130.f, 112.f});
    ASSERT_TRUE(tip->visible());

    std::this_thread::sleep_for(std::chrono::milliseconds(70));
    tip->setPointer({130.f, 112.f});
    EXPECT_FALSE(tip->visible());

    // It does not reopen while the pointer is still on the trigger.
    tip->setPointer({130.f, 112.f});
    EXPECT_FALSE(tip->visible());

    // Leaving and entering again shows it again.
    tip->notifyHover(false);
    tip->notifyHover(true);
    tip->setPointer({130.f, 112.f});
    EXPECT_TRUE(tip->visible());
}

TEST(Tooltip, ManualAndDisabledControlShowing) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto manual = std::make_unique<bul::Tooltip>(std::make_unique<bul::Label>("Trigger"));
    manual->content("Tip");
    manual->manual(true);
    manual->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);
    manual->notifyHover(true);
    manual->setPointer({130.f, 112.f});
    EXPECT_FALSE(manual->visible()); // hover is ignored in manual mode

    manual->visible(true);
    EXPECT_TRUE(manual->visible());
    manual->notifyHover(false);
    EXPECT_TRUE(manual->visible()); // hover leave is ignored too
    manual->hide();
    EXPECT_FALSE(manual->visible());

    auto disabled = std::make_unique<bul::Tooltip>(std::make_unique<bul::Label>("Trigger"));
    disabled->content("Tip");
    disabled->disabled(true);
    disabled->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);
    disabled->notifyHover(true);
    disabled->setPointer({130.f, 112.f});
    EXPECT_FALSE(disabled->visible());
    disabled->visible(true);
    EXPECT_FALSE(disabled->visible());
}

TEST(Tooltip, WrapsLongContentIntoSeveralLines) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto tip = std::make_unique<bul::Tooltip>(std::make_unique<bul::Label>("Trigger"));
    tip->content("This tooltip text is deliberately long enough that it needs more than one line");
    tip->layout({100.f, 100.f, 60.f, 24.f}, theme, canvas);
    EXPECT_GT(tip->bubbleRect().height, 21.f); // one line is 21 high
    EXPECT_LE(tip->bubbleRect().width, 200.f + 2.f * 8.f);
}

TEST(Tooltip, BuilderWrapsALabelWithTooltipOptions) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::spec::Builder ui;
    ui.tooltip("Hover me", "Tip", [](bul::Tooltip& tip) {
        tip.placement(bul::Tooltip::Placement::Top);
        tip.effect(bul::Tooltip::Effect::Light);
        tip.openDelay(0.2f);
    });
    auto tree = ui.build();
    ASSERT_EQ(tree->children().size(), 1u);
    auto* tip = dynamic_cast<bul::Tooltip*>(tree->children()[0]);
    ASSERT_NE(tip, nullptr);
    EXPECT_EQ(tip->contentText(), "Tip");
    EXPECT_EQ(tip->placement(), bul::Tooltip::Placement::Top);
    EXPECT_EQ(tip->effect(), bul::Tooltip::Effect::Light);
    EXPECT_FLOAT_EQ(tip->openDelay(), 0.2f);
    ASSERT_EQ(tip->children().size(), 1u);
    auto* label = dynamic_cast<bul::Label*>(tip->children()[0]);
    ASSERT_NE(label, nullptr);
    EXPECT_EQ(label->text(), "Hover me");
}
