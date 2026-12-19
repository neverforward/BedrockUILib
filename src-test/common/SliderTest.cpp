#include "gtest/gtest.h"

#include <algorithm>
#include <memory>
#include <string>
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

[[nodiscard]] std::size_t countColor(bul::test::FakeCanvas const& canvas, bul::Rgba color) {
    std::size_t count = 0;
    for (auto const& fill : canvas.fills) {
        if (fill.color == color) {
            ++count;
        }
    }
    return count;
}

/// The leftmost x of every fill in `color`; the handle is painted in theme.text.
[[nodiscard]] float leftmostFill(bul::test::FakeCanvas const& canvas, bul::Rgba color) {
    float left = 1e9f;
    for (auto const& fill : canvas.fills) {
        if (fill.color == color) {
            left = std::min(left, fill.rect.x);
        }
    }
    return left;
}

} // namespace

TEST(Slider, MeasuresTheTrackAndItsLabel) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Slider slider;
    bul::Size   size = slider.measure(0.f, theme, canvas);
    EXPECT_FLOAT_EQ(size.height, 20.f);
    EXPECT_FLOAT_EQ(size.width, 60.f); // the minimum track width

    slider.text("Mic Volume: 100%");
    size = slider.measure(0.f, theme, canvas);
    EXPECT_GT(size.width, 60.f); // the label widens the track

    EXPECT_FLOAT_EQ(slider.measure(40.f, theme, canvas).width, 40.f);
}

TEST(Slider, ValueClampsAndSnapsWithoutReporting) {
    std::vector<float> changes;
    bul::Slider        slider;
    slider.minimum(0.f);
    slider.maximum(10.f);
    slider.step(2.f);
    slider.onValueChange([&changes](float value) { changes.push_back(value); });

    slider.value(5.2f);
    EXPECT_FLOAT_EQ(slider.value(), 6.f); // snapped to the nearest step
    slider.value(-3.f);
    EXPECT_FLOAT_EQ(slider.value(), 0.f);
    slider.value(99.f);
    EXPECT_FLOAT_EQ(slider.value(), 10.f);
    EXPECT_TRUE(changes.empty()); // programmatic values are silent

    slider.step(0.f);
    slider.value(3.3f);
    EXPECT_FLOAT_EQ(slider.value(), 3.3f); // continuous
}

TEST(Slider, ClickAndDragChangeTheValue) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();
    std::vector<float>    changes;

    bul::Slider slider;
    slider.minimum(0.f);
    slider.maximum(100.f);
    slider.step(1.f);
    slider.onValueChange([&changes](float value) { changes.push_back(value); });
    slider.layout({0.f, 0.f, 100.f, 20.f}, theme, canvas);

    slider.activateAt({50.f, 10.f});
    EXPECT_FLOAT_EQ(slider.value(), 50.f);
    ASSERT_EQ(changes.size(), 1u);
    EXPECT_FLOAT_EQ(changes.back(), 50.f);

    slider.activateAt({50.f, 10.f});
    EXPECT_EQ(changes.size(), 1u); // the same value does not report again

    EXPECT_TRUE(slider.press({0.f, 10.f})); // captures the pointer
    EXPECT_FLOAT_EQ(slider.value(), 0.f);
    slider.drag({100.f, 10.f});
    EXPECT_FLOAT_EQ(slider.value(), 100.f);
    slider.release();
    slider.drag({-50.f, 10.f}); // a drag outside the track clamps
    EXPECT_FLOAT_EQ(slider.value(), 0.f);
    slider.drag({500.f, 10.f});
    EXPECT_FLOAT_EQ(slider.value(), 100.f);
    EXPECT_EQ(changes.size(), 5u);
}

TEST(Slider, KeyboardMovesByStepAndJumps) {
    std::vector<float> changes;
    bul::Slider        slider;
    slider.minimum(0.f);
    slider.maximum(100.f);
    slider.step(10.f);
    slider.onValueChange([&changes](float value) { changes.push_back(value); });

    EXPECT_TRUE(slider.key({bul::Key::Right, false, false}));
    EXPECT_FLOAT_EQ(slider.value(), 10.f);
    EXPECT_TRUE(slider.key({bul::Key::Up, false, false}));
    EXPECT_FLOAT_EQ(slider.value(), 20.f);
    EXPECT_TRUE(slider.key({bul::Key::Right, false, true})); // Shift: ten steps
    EXPECT_FLOAT_EQ(slider.value(), 100.f);
    EXPECT_TRUE(slider.key({bul::Key::Left, false, false}));
    EXPECT_FLOAT_EQ(slider.value(), 90.f);
    EXPECT_TRUE(slider.key({bul::Key::Home, false, false}));
    EXPECT_FLOAT_EQ(slider.value(), 0.f);
    EXPECT_TRUE(slider.key({bul::Key::End, false, false}));
    EXPECT_FLOAT_EQ(slider.value(), 100.f);
    EXPECT_FALSE(slider.key({bul::Key::Enter, false, false}));
    EXPECT_EQ(changes.size(), 6u);

    bul::Slider continuous;
    continuous.minimum(0.f);
    continuous.maximum(1.f);
    continuous.step(0.f);
    EXPECT_TRUE(continuous.key({bul::Key::Right, false, false}));
    EXPECT_FLOAT_EQ(continuous.value(), 0.05f); // 5% of the range
}

TEST(Slider, ReadOnlyAndDisabledIgnoreInput) {
    bul::Theme const      theme = testTheme();
    bul::test::FakeCanvas canvas;

    bul::Slider slider;
    slider.maximum(100.f);
    slider.value(30.f);
    slider.layout({0.f, 0.f, 100.f, 20.f}, theme, canvas);

    slider.readOnly(true);
    EXPECT_TRUE(slider.focusable());
    EXPECT_TRUE(slider.interactive());
    EXPECT_TRUE(slider.state("read-only"));
    slider.activateAt({80.f, 10.f});
    EXPECT_FALSE(slider.press({80.f, 10.f}));
    slider.drag({80.f, 10.f});
    EXPECT_TRUE(slider.key({bul::Key::End, false, false})); // consumed, but no change
    EXPECT_FLOAT_EQ(slider.value(), 30.f);

    slider.readOnly(false);
    slider.disabled(true);
    EXPECT_TRUE(slider.state("disabled"));
    EXPECT_FALSE(slider.focusable());
    EXPECT_FALSE(slider.interactive());
    slider.activateAt({80.f, 10.f});
    slider.drag({80.f, 10.f});
    EXPECT_FALSE(slider.key({bul::Key::End, false, false}));
    EXPECT_FLOAT_EQ(slider.value(), 30.f);
}

TEST(Slider, HandleFollowsTheValueAndTheLabelIsLiteral) {
    bul::Theme const      theme = testTheme();
    bul::test::FakeCanvas canvas;

    bul::Slider slider;
    // The slider does not substitute a value into the label: whatever the
    // caller puts in is what gets painted, braces included.
    slider.text("Mic Volume: {value}%");
    slider.minimum(0.f);
    slider.maximum(100.f);
    slider.step(1.f);
    slider.layout({0.f, 0.f, 120.f, 20.f}, theme, canvas);

    slider.value(0.f);
    bul::test::FakeCanvas low;
    slider.paint(low, theme);
    EXPECT_FLOAT_EQ(leftmostFill(low, theme.text), 0.f);
    ASSERT_EQ(low.texts.size(), 1u);
    EXPECT_EQ(low.texts[0].value, "Mic Volume: {value}%");

    slider.value(100.f);
    bul::test::FakeCanvas high;
    slider.paint(high, theme);
    EXPECT_FLOAT_EQ(leftmostFill(high, theme.text), 115.f); // width - handle width
    ASSERT_EQ(high.texts.size(), 1u);
    EXPECT_EQ(high.texts[0].value, "Mic Volume: {value}%");

    // The caller can build its own label from valueText().
    slider.value(42.f);
    EXPECT_EQ(slider.valueText(), "42");
    slider.minimum(0.f);
    slider.maximum(1.f);
    slider.step(0.f);
    slider.value(0.5f);
    EXPECT_EQ(slider.valueText(), "0.5");
}

TEST(Slider, FieldStatesReachTheSlider) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto field = std::make_unique<bul::Field>();
    field->label("Mic");
    auto         slider = std::make_unique<bul::Slider>();
    bul::Slider* raw    = slider.get();
    slider->text("Volume: 70%");
    field->control(std::move(slider));
    field->layout({0.f, 0.f, 160.f, 60.f}, theme, canvas);

    field->disabled(true);
    EXPECT_TRUE(raw->disabled());
    std::vector<bul::Widget*> focusables;
    raw->collectFocusables(focusables);
    EXPECT_TRUE(focusables.empty());

    field->disabled(false);
    field->invalid(true);
    bul::test::FakeCanvas painted;
    field->paint(painted, theme);
    EXPECT_GT(countColor(painted, theme.invalid), 0u);
}

TEST(Slider, JoinsSpecTreesAndTheBuilder) {
    auto fromNode = bul::spec::build(bul::spec::Slider{
        .text    = "Mic Volume: 100%",
        .minimum = 0.f,
        .maximum = 100.f,
        .step    = 10.f,
        .value   = 40.f,
    });
    auto* nodeSlider = dynamic_cast<bul::Slider*>(fromNode.get());
    ASSERT_NE(nodeSlider, nullptr);
    EXPECT_EQ(nodeSlider->text(), "Mic Volume: 100%");
    EXPECT_FLOAT_EQ(nodeSlider->value(), 40.f);

    bul::spec::Builder ui;
    ui.slider("Mic Volume: 100%", 100.f, [](bul::Slider& slider) { slider.step(5.f); });
    auto tree = ui.build();
    ASSERT_EQ(tree->children().size(), 1u);
    auto* built = dynamic_cast<bul::Slider*>(tree->children()[0]);
    ASSERT_NE(built, nullptr);
    EXPECT_FLOAT_EQ(built->value(), 100.f);
    EXPECT_FLOAT_EQ(built->step(), 5.f);
}