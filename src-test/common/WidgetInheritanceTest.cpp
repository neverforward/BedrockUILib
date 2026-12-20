#include "gtest/gtest.h"

#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include "FakeCanvas.h"

#include "bul/Theme.h"
#include "bul/Widget.h"

namespace {

[[nodiscard]] bul::Theme testTheme() {
    bul::Theme theme = bul::Theme::neutral();
    theme.fontScale  = 1.f;
    return theme;
}

[[nodiscard]] bool hasFill(bul::test::FakeCanvas const& canvas, bul::Rgba color, float x, float width) {
    for (auto const& fill : canvas.fills) {
        if (fill.color == color && fill.rect.x == x && fill.rect.width == width) {
            return true;
        }
    }
    return false;
}

/// A subclass of a built-in control: it inherits `Button`, keeps its drawing and
/// adds an accent stripe at its left edge.
class StripedButton final : public bul::Button {
public:
    using Button::Button;

    [[nodiscard]] std::string_view typeName() const noexcept override { return "StripedButton"; }

    void paintContent(bul::Canvas& canvas, bul::Theme const& theme) const override {
        bul::Button::paintContent(canvas, theme);
        bul::Rect const box = bounds();
        canvas.fill({box.x, box.y, 3.f, box.height}, theme.accent, 1.f);
    }
};

/// A widget written by a consumer, meant to be inherited in turn: nothing marks
/// it `final`.
class Gauge : public bul::Widget {
public:
    [[nodiscard]] std::string_view typeName() const noexcept override { return "InheritGauge"; }

    [[nodiscard]] bul::Size measureContent(float, bul::Theme const&, bul::Canvas const&) const override {
        return {40.f, 8.f};
    }

    void paintContent(bul::Canvas& canvas, bul::Theme const& theme) const override {
        canvas.fill(bounds(), theme.accent, 1.f);
    }
};

/// A subclass of the consumer's own widget.
class ThickGauge final : public Gauge {
public:
    [[nodiscard]] std::string_view typeName() const noexcept override { return "ThickGauge"; }

    [[nodiscard]] bul::Size measureContent(float, bul::Theme const&, bul::Canvas const&) const override {
        return {40.f, 20.f};
    }
};

class FancyButton final : public bul::Button {
public:
    FancyButton() : Button("Fancy") {}

    [[nodiscard]] std::string_view typeName() const noexcept override { return "FancyButton"; }
};

} // namespace

TEST(WidgetInheritance, BuiltInButtonCanBeSubclassedAndStillDrawsItself) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bool clicked = false;
    StripedButton button{"Go", [&clicked] { clicked = true; }};
    EXPECT_EQ(button.typeName(), "StripedButton");
    EXPECT_EQ(button.text(), "Go");

    bul::Size const size = button.measure(200.f, theme, canvas);
    EXPECT_GT(size.width, 0.f);
    EXPECT_GT(size.height, 0.f);

    button.layout({10.f, 20.f, size.width, size.height}, theme, canvas);
    button.paint(canvas, theme);

    // The base Button paint ran (its primary fill sits inside the 1 unit
    // border), and the subclass painted the stripe on top.
    EXPECT_TRUE(hasFill(canvas, theme.primary, 11.f, size.width - 2.f));
    EXPECT_TRUE(hasFill(canvas, theme.accent, 10.f, 3.f));

    button.activate();
    EXPECT_TRUE(clicked);
}

TEST(WidgetInheritance, ConsumerWidgetCanBeSubclassedInTurn) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    ThickGauge thick;
    EXPECT_EQ(thick.typeName(), "ThickGauge");
    EXPECT_FLOAT_EQ(thick.measure(100.f, theme, canvas).height, 20.f);

    thick.layout({0.f, 0.f, 40.f, 20.f}, theme, canvas);
    thick.paint(canvas, theme);
    EXPECT_FALSE(canvas.fills.empty());
}

TEST(WidgetInheritance, RegisteredSubclassOfABuiltInCanBeCreatedByName) {
    ASSERT_TRUE(bul::registerWidget<FancyButton>("FancyButton"));

    auto made = bul::createWidget("FancyButton");
    ASSERT_NE(made, nullptr);
    auto* fancy = dynamic_cast<FancyButton*>(made.get());
    ASSERT_NE(fancy, nullptr);
    EXPECT_EQ(fancy->typeName(), "FancyButton");
    EXPECT_EQ(fancy->text(), "Fancy");

    EXPECT_TRUE(bul::unregisterWidget("FancyButton"));
}
