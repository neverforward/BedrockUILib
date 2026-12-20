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

TEST(Link, MeasuresTextWithPadding) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Link link{"Open settings"};
    // 13 code points * 6 units + 2 * 2 padding; 9 line height + 2 * 1 padding.
    bul::Size const size = link.measure(1000.f, theme, canvas);
    EXPECT_FLOAT_EQ(size.width, 82.f);
    EXPECT_FLOAT_EQ(size.height, 11.f);
    EXPECT_EQ(link.typeName(), "Link");
}

TEST(Link, PaintsAccentTextAndAnUnderlineThatStrengthensOnHover) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Link link{"Docs"};
    bul::Size const size = link.measure(1000.f, theme, canvas);
    link.layout({0.f, 0.f, size.width, size.height}, theme, canvas);
    link.paint(canvas, theme);

    ASSERT_EQ(canvas.texts.size(), 1u);
    EXPECT_EQ(canvas.texts[0].value, "Docs");
    EXPECT_EQ(canvas.texts[0].color, theme.accent);
    ASSERT_EQ(canvas.fills.size(), 1u);
    EXPECT_EQ(canvas.fills[0].color, theme.accent);
    EXPECT_FLOAT_EQ(canvas.fills[0].alpha, 0.55f);
    EXPECT_FLOAT_EQ(canvas.fills[0].rect.height, 1.f);
    EXPECT_FLOAT_EQ(canvas.fills[0].rect.width, 24.f); // 4 code points * 6

    link.notifyHover(true);
    bul::test::FakeCanvas hovered;
    link.paint(hovered, theme);
    ASSERT_EQ(hovered.fills.size(), 1u);
    EXPECT_FLOAT_EQ(hovered.fills[0].alpha, 1.f);
}

TEST(Link, RunsTheHandlerOnClick) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    int     clicked = 0;
    bul::Link link{"Reset", [&clicked] { ++clicked; }};
    EXPECT_TRUE(link.interactive());

    bul::Size const size = link.measure(1000.f, theme, canvas);
    link.layout({0.f, 0.f, size.width, size.height}, theme, canvas);
    EXPECT_EQ(link.hitTest({2.f, size.height / 2.f}), &link);

    link.notifyClick({2.f, size.height / 2.f});
    EXPECT_EQ(clicked, 1);

    link.onClick([&clicked] { clicked += 10; });
    link.notifyClick({2.f, size.height / 2.f});
    EXPECT_EQ(clicked, 11);

    bul::Link plain{"Plain"};
    EXPECT_FALSE(plain.interactive());
}

TEST(Link, StyleColourOverridesTheAccent) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Link link{"Styled"};
    bul::Rgba const green = bul::Rgba::fromRgb(0x00CC66);
    link.style(bul::Style{.color = green});

    bul::Size const size = link.measure(1000.f, theme, canvas);
    link.layout({0.f, 0.f, size.width, size.height}, theme, canvas);
    link.paint(canvas, theme);

    ASSERT_EQ(canvas.texts.size(), 1u);
    EXPECT_EQ(canvas.texts[0].color, green);
}

TEST(Link, SpecAndBuilderCreateTheLink) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    int clicked = 0;
    auto built  = bul::spec::build(bul::spec::Link{.text = "Spec", .onClick = [&clicked] { ++clicked; }});
    auto* fromSpec = dynamic_cast<bul::Link*>(built.get());
    ASSERT_NE(fromSpec, nullptr);
    EXPECT_EQ(fromSpec->text(), "Spec");
    EXPECT_TRUE(fromSpec->interactive());
    bul::Size const specSize = fromSpec->measure(1000.f, theme, canvas);
    fromSpec->layout({0.f, 0.f, specSize.width, specSize.height}, theme, canvas);
    fromSpec->notifyClick({2.f, specSize.height / 2.f});
    EXPECT_EQ(clicked, 1);

    bul::spec::Builder ui;
    ui.link("Builder", [&clicked] { clicked += 2; }, [](bul::Link& link) { link.text("Builder!"); });
    auto tree = ui.build();
    ASSERT_EQ(tree->children().size(), 1u);
    auto* fromBuilder = dynamic_cast<bul::Link*>(tree->children()[0]);
    ASSERT_NE(fromBuilder, nullptr);
    EXPECT_EQ(fromBuilder->text(), "Builder!");
    bul::Size const builderSize = fromBuilder->measure(1000.f, theme, canvas);
    fromBuilder->layout({0.f, 0.f, builderSize.width, builderSize.height}, theme, canvas);
    fromBuilder->notifyClick({2.f, builderSize.height / 2.f});
    EXPECT_EQ(clicked, 3);
}
