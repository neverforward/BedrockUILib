#include "gtest/gtest.h"

#include <memory>
#include <string>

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

} // namespace

TEST(Breadcrumb, MeasuresTheWholeTrail) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Breadcrumb trail;
    trail.item("Home").item("Settings").item("Audio");

    // Font scale 0.85: a code point is 5.1 units wide and a line is 7.65 high.
    // Each item adds 8 padding, each "/" slot adds 5.1 + 4.
    bul::Size const size = trail.measure(1000.f, theme, canvas);
    EXPECT_NEAR(size.width, 128.9f, 0.01f);
    EXPECT_NEAR(size.height, 11.65f, 0.01f);

    bul::Breadcrumb empty;
    EXPECT_EQ(empty.measure(1000.f, theme, canvas).width, 0.f);
}

TEST(Breadcrumb, ClickingALinkRunsItsHandlerAndTheLastItemIsCurrent) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    int home     = 0;
    int audio    = 0;
    int settings = 0;
    bul::Breadcrumb trail;
    trail.item("Home", [&home] { ++home; });
    trail.item("Settings", [&settings] { ++settings; });
    trail.item("Audio", [&audio] { ++audio; });

    EXPECT_TRUE(trail.isLink(0));
    EXPECT_TRUE(trail.isLink(1));
    EXPECT_FALSE(trail.isLink(2)); // the last item is the current page
    EXPECT_TRUE(trail.interactive());

    bul::Size const size = trail.measure(1000.f, theme, canvas);
    trail.layout({0.f, 0.f, size.width, size.height}, theme, canvas);
    float const midY = size.height / 2.f;

    EXPECT_EQ(trail.hitTest({2.f, midY}), &trail);
    trail.notifyClick({2.f, midY}); // first item, inside its padded box
    EXPECT_EQ(home, 1);
    EXPECT_EQ(settings, 0);

    // Middle item: starts after Home (28.4) and the first separator slot (9.1).
    trail.notifyClick({28.4f + 9.1f + 2.f, midY});
    EXPECT_EQ(settings, 1);

    // The last item has a handler but is the current page, so it does nothing.
    trail.notifyClick({size.width - 2.f, midY});
    EXPECT_EQ(audio, 0);
}

TEST(Breadcrumb, WithoutLinksItIsNotInteractive) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    int only = 0;
    bul::Breadcrumb trail;
    trail.item("Only", [&only] { ++only; });

    EXPECT_FALSE(trail.interactive());
    EXPECT_FALSE(trail.isLink(0));
    bul::Size const size = trail.measure(1000.f, theme, canvas);
    trail.layout({0.f, 0.f, size.width, size.height}, theme, canvas);
    EXPECT_EQ(trail.hitTest({2.f, size.height / 2.f}), nullptr);

    trail.notifyClick({2.f, size.height / 2.f});
    EXPECT_EQ(only, 0);
}

TEST(Breadcrumb, PaintsLinksAccentCurrentMutedAndHoverHighlights) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Breadcrumb trail;
    trail.item("Home", [] {});
    trail.item("Audio");

    bul::Size const size = trail.measure(1000.f, theme, canvas);
    trail.layout({0.f, 0.f, size.width, size.height}, theme, canvas);
    trail.paint(canvas, theme);

    ASSERT_EQ(canvas.texts.size(), 3u); // Home, "/", Audio
    EXPECT_EQ(canvas.texts[0].value, "Home");
    EXPECT_EQ(canvas.texts[0].color, theme.accent);
    EXPECT_EQ(canvas.texts[1].value, "/");
    EXPECT_EQ(canvas.texts[1].color, theme.textMuted);
    EXPECT_EQ(canvas.texts[2].value, "Audio");
    EXPECT_EQ(canvas.texts[2].color, theme.textMuted);
    EXPECT_TRUE(canvas.fills.empty());

    // Hover the link: its padded box gets a subtle accent background.
    trail.notifyHover(true);
    trail.setPointer({2.f, size.height / 2.f});
    bul::test::FakeCanvas hovered;
    trail.paint(hovered, theme);
    ASSERT_EQ(hovered.fills.size(), 1u);
    EXPECT_EQ(hovered.fills[0].rect.x, 0.f);
    EXPECT_NEAR(hovered.fills[0].rect.width, 28.4f, 0.01f);

    // Leaving clears the highlight.
    trail.notifyHover(false);
    bul::test::FakeCanvas left;
    trail.paint(left, theme);
    EXPECT_TRUE(left.fills.empty());
}

TEST(Breadcrumb, CustomSeparatorAndOnItemClickIndex) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    int clicked = 0;
    bul::Breadcrumb trail;
    trail.separator(">");
    trail.item("Root");
    trail.item("Users");
    trail.item("Profile");
    trail.onItemClick(1, [&clicked] { ++clicked; });

    EXPECT_EQ(trail.separator(), ">");
    EXPECT_EQ(trail.count(), 3u);
    EXPECT_EQ(trail.items()[0].text, "Root");
    EXPECT_FALSE(trail.isLink(0));
    EXPECT_TRUE(trail.isLink(1));

    bul::Size const size = trail.measure(1000.f, theme, canvas);
    trail.layout({0.f, 0.f, size.width, size.height}, theme, canvas);
    trail.paint(canvas, theme);

    int separators = 0;
    for (auto const& text : canvas.texts) {
        if (text.value == ">") {
            ++separators;
        }
    }
    EXPECT_EQ(separators, 2);

    // Second item: Root (4 code points + 8 = 28.4), then the ">" slot (5.1 + 4).
    trail.notifyClick({28.4f + 9.1f + 2.f, size.height / 2.f});
    EXPECT_EQ(clicked, 1);
}

TEST(Breadcrumb, SpecAndBuilderBuildTheTrail) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto built = bul::spec::build(bul::spec::Breadcrumb{
        .separator = ">",
        .items     = {{.text = "Home", .onClick = [] {}}, {.text = "Audio"}},
    });
    auto* fromSpec = dynamic_cast<bul::Breadcrumb*>(built.get());
    ASSERT_NE(fromSpec, nullptr);
    EXPECT_EQ(fromSpec->count(), 2u);
    EXPECT_EQ(fromSpec->separator(), ">");
    EXPECT_TRUE(fromSpec->isLink(0));
    EXPECT_FALSE(fromSpec->isLink(1));

    bul::spec::Builder ui;
    ui.breadcrumb({"Dashboard", "Settings", "Audio"}, [](bul::Breadcrumb& trail) {
        trail.onItemClick(0, [] {});
        trail.onItemClick(1, [] {});
    });
    auto tree = ui.build();
    ASSERT_EQ(tree->children().size(), 1u);
    auto* fromBuilder = dynamic_cast<bul::Breadcrumb*>(tree->children()[0]);
    ASSERT_NE(fromBuilder, nullptr);
    EXPECT_EQ(fromBuilder->count(), 3u);
    EXPECT_TRUE(fromBuilder->isLink(0));
    EXPECT_TRUE(fromBuilder->isLink(1));
    EXPECT_FALSE(fromBuilder->isLink(2));
    EXPECT_TRUE(fromBuilder->interactive());

    bul::Size const size = fromBuilder->measure(1000.f, theme, canvas);
    EXPECT_GT(size.width, 0.f);
}
