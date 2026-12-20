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

TEST(Breadcrumb, IsComposedOfLabelledLinksAndMeasuresThatRow) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Breadcrumb trail;
    trail.item("Home", [] {}).item("Settings", [] {}).item("Audio");

    // Home and Settings are XSmall link buttons (text 0.8 scale + 6 padding a
    // side), the separators and the current page are 0.8 labels, and the row
    // adds 4 units per gap.
    bul::Size const size = trail.measure(1000.f, theme, canvas);
    EXPECT_NEAR(size.width, 131.2f, 0.01f);
    EXPECT_NEAR(size.height, 9.2f, 0.01f);

    ASSERT_EQ(trail.children().size(), 1u);
    auto* const row = dynamic_cast<bul::Stack*>(trail.children()[0]);
    ASSERT_NE(row, nullptr);
    ASSERT_EQ(row->children().size(), 5u);
    auto* const homeButton = dynamic_cast<bul::Button*>(row->children()[0]);
    ASSERT_NE(homeButton, nullptr);
    EXPECT_EQ(homeButton->type(), bul::Button::Type::Link);
    EXPECT_EQ(homeButton->size(), bul::Button::Size::XSmall);
    EXPECT_NE(dynamic_cast<bul::Label*>(row->children()[1]), nullptr); // "/"
    auto* const settingsButton = dynamic_cast<bul::Button*>(row->children()[2]);
    ASSERT_NE(settingsButton, nullptr);
    EXPECT_EQ(settingsButton->type(), bul::Button::Type::Link);
    EXPECT_NE(dynamic_cast<bul::Label*>(row->children()[3]), nullptr); // "/"
    EXPECT_NE(dynamic_cast<bul::Label*>(row->children()[4]), nullptr); // Audio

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

    // The first item is a link button: clicking it runs its handler.
    bul::Widget* hit  = trail.hitTest({2.f, 4.f});
    auto*        link = dynamic_cast<bul::Button*>(hit);
    ASSERT_NE(link, nullptr);
    EXPECT_EQ(link->type(), bul::Button::Type::Link);
    link->notifyClick({2.f, 4.f});
    EXPECT_EQ(home, 1);

    // The current page is a plain muted Label, not a button.
    bul::Widget* last = trail.hitTest({size.width - 2.f, 4.f});
    ASSERT_NE(last, nullptr);
    EXPECT_EQ(dynamic_cast<bul::Button*>(last), nullptr);
    EXPECT_EQ(dynamic_cast<bul::Label*>(last)->text(), "Audio");
    EXPECT_FALSE(last->interactive());
    last->notifyClick({size.width - 2.f, 4.f});
    EXPECT_EQ(audio, 0);

    // Settings is a link button too.
    bul::Widget* middle       = trail.hitTest({46.f, 4.f});
    auto*        settingsLink = dynamic_cast<bul::Button*>(middle);
    ASSERT_NE(settingsLink, nullptr);
    settingsLink->notifyClick({46.f, 4.f});
    EXPECT_EQ(settings, 1);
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
    bul::Widget* hit = trail.hitTest({2.f, size.height / 2.f});
    ASSERT_NE(hit, nullptr);
    EXPECT_EQ(dynamic_cast<bul::Button*>(hit), nullptr);
    hit->notifyClick({2.f, size.height / 2.f});
    EXPECT_EQ(only, 0);
}

TEST(Breadcrumb, LinkButtonsTurnAccentOnHoverAndCurrentStaysMuted) {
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
    EXPECT_EQ(canvas.texts[0].color, theme.text); // a link button is plain until hovered
    EXPECT_EQ(canvas.texts[1].value, "/");
    EXPECT_EQ(canvas.texts[1].color, theme.textMuted);
    EXPECT_EQ(canvas.texts[2].value, "Audio");
    EXPECT_EQ(canvas.texts[2].color, theme.textMuted);
    EXPECT_TRUE(canvas.fills.empty());

    // Hovering the link button turns its text accent.
    bul::Widget* hit = trail.hitTest({2.f, size.height / 2.f});
    auto*        button = dynamic_cast<bul::Button*>(hit);
    ASSERT_NE(button, nullptr);
    button->notifyHover(true);
    bul::test::FakeCanvas hovered;
    trail.paint(hovered, theme);
    ASSERT_EQ(hovered.texts.size(), 3u);
    EXPECT_EQ(hovered.texts[0].color, theme.accent);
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

    // Root label (19.2), gap (4), ">" label (4.8), gap (4): Users starts at 32.
    bul::Widget* hit  = trail.hitTest({34.f, 4.f});
    auto*        link = dynamic_cast<bul::Button*>(hit);
    ASSERT_NE(link, nullptr);
    link->notifyClick({34.f, 4.f});
    EXPECT_EQ(clicked, 1);
}

TEST(Breadcrumb, AHandlerMayEditTheTrailWithoutDestroyingItsLink) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Breadcrumb* trail = nullptr;
    bul::Breadcrumb  crumbs;
    trail = &crumbs;
    crumbs.item("Home", [trail] { trail->clear(); });
    crumbs.item("Audio");

    bul::Size const size = crumbs.measure(1000.f, theme, canvas);
    crumbs.layout({0.f, 0.f, size.width, size.height}, theme, canvas);
    bul::Widget* hit = crumbs.hitTest({2.f, 4.f});
    ASSERT_NE(dynamic_cast<bul::Button*>(hit), nullptr);
    hit->notifyClick({2.f, 4.f}); // clears the trail while the link is running
    EXPECT_EQ(crumbs.count(), 0u);

    // The rebuild happens on the next measure, so the row is now empty.
    EXPECT_EQ(crumbs.measure(1000.f, theme, canvas).width, 0.f);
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
