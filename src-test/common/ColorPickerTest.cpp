#include "gtest/gtest.h"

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

/// Panel geometry for a trigger at (0, 0) sized 26 x 26 (Medium), no predefine
/// swatches and no alpha strip. Mirrors the constants in ColorPicker.cpp.
struct Geometry {
    bul::Rect sv{8.f, 38.f, 176.f, 112.f};
    bul::Rect hue{192.f, 38.f, 10.f, 112.f};
    bul::Rect field{8.f, 156.f, 102.f, 19.f};
    bul::Rect clear{116.f, 156.f, 36.f, 19.f};
    bul::Rect confirm{158.f, 156.f, 44.f, 19.f};
};

} // namespace

TEST(ColorPicker, FormatsTheBoundColour) {
    bul::ColorPicker picker{bul::Rgba::fromRgb(0x409EFF)};
    EXPECT_EQ(picker.valueText(), "#409EFF");

    picker.colorFormat(bul::ColorPicker::Format::Rgb);
    EXPECT_EQ(picker.valueText(), "rgb(64, 158, 255)");

    picker.colorFormat(bul::ColorPicker::Format::Hsl);
    EXPECT_EQ(picker.valueText(), "hsl(210, 100%, 63%)");

    picker.colorFormat(bul::ColorPicker::Format::Hsv);
    EXPECT_EQ(picker.valueText(), "hsv(210, 75%, 100%)");

    // With alpha shown, the hex form grows a byte and the others gain alpha.
    picker.colorFormat(bul::ColorPicker::Format::Hex);
    picker.value(bul::Rgba::fromArgb(0x80409EFF));
    picker.showAlpha(true);
    EXPECT_EQ(picker.valueText(), "#409EFF80");
    picker.colorFormat(bul::ColorPicker::Format::Rgb);
    EXPECT_EQ(picker.valueText(), "rgba(64, 158, 255, 0.5)");

    picker.clear();
    EXPECT_TRUE(picker.empty());
    EXPECT_EQ(picker.valueText(), "");
}

TEST(ColorPicker, TriggerSizeFollowsTheSizeOption) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::ColorPicker picker;
    EXPECT_EQ(picker.measure(1000.f, theme, canvas).width, 26.f);
    EXPECT_EQ(picker.measure(1000.f, theme, canvas).height, 26.f);

    picker.size(bul::ColorPicker::Size::Small);
    EXPECT_EQ(picker.measure(1000.f, theme, canvas).width, 22.f);

    picker.size(bul::ColorPicker::Size::Mini);
    EXPECT_EQ(picker.measure(1000.f, theme, canvas).width, 18.f);
}

TEST(ColorPicker, ClickOpensThePanelAndOkCommits) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();
    Geometry const        g{};

    bul::ColorPicker picker{bul::Rgba::fromRgb(0xFF0000)};
    int              changes = 0;
    int              actives = 0;
    bul::Rgba        last{};
    picker.onChange([&](bul::Rgba color) {
        ++changes;
        last = color;
    });
    picker.onActiveChange([&](bul::Rgba) { ++actives; });

    picker.layout({0.f, 0.f, 26.f, 26.f}, theme, canvas);
    EXPECT_TRUE(picker.interactive());
    ASSERT_EQ(picker.hitTest({5.f, 5.f}), &picker);

    picker.notifyClick({5.f, 5.f}); // activateAt opens the panel
    EXPECT_TRUE(picker.open());
    std::vector<bul::Widget*> overlays;
    picker.collectOverlays(overlays);
    ASSERT_EQ(overlays.size(), 1u);
    EXPECT_EQ(picker.overlayHitTest({900.f, 900.f}), &picker);

    // Dragging to the bottom-left of the square turns the active colour black.
    EXPECT_TRUE(picker.press({g.sv.x + 2.f, g.sv.bottom() - 2.f}));
    picker.drag({g.sv.x + 1.f, g.sv.bottom() - 1.f});
    picker.release();
    EXPECT_GT(actives, 0);
    EXPECT_EQ(changes, 0); // nothing is committed while dragging

    EXPECT_TRUE(picker.press({180.f, 165.f})); // OK
    EXPECT_FALSE(picker.open());
    EXPECT_EQ(changes, 1);
    EXPECT_LT(last.r, 0.1f);
    EXPECT_LT(last.g, 0.1f);
    EXPECT_LT(last.b, 0.1f);
    EXPECT_EQ(picker.value(), last);
}

TEST(ColorPicker, ClearCommitsTransparentAndCloses) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();
    Geometry const        g{};

    bul::ColorPicker picker{bul::Rgba::fromRgb(0xFF0000)};
    int              changes = 0;
    bul::Rgba        last{};
    picker.onChange([&](bul::Rgba color) {
        ++changes;
        last = color;
    });
    picker.layout({0.f, 0.f, 26.f, 26.f}, theme, canvas);
    picker.open(true);

    EXPECT_TRUE(picker.press({g.clear.x + 4.f, g.clear.y + 4.f}));
    EXPECT_EQ(changes, 1);
    EXPECT_EQ(last, bul::Rgba{});
    EXPECT_TRUE(picker.empty());
    EXPECT_FALSE(picker.open());
}

TEST(ColorPicker, DisabledDoesNotOpenOrPress) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::ColorPicker picker;
    picker.disabled(true);
    picker.layout({0.f, 0.f, 26.f, 26.f}, theme, canvas);

    EXPECT_FALSE(picker.interactive());
    EXPECT_FALSE(picker.focusable());
    EXPECT_FALSE(picker.acceptsTextInput());
    picker.notifyClick({5.f, 5.f});
    EXPECT_FALSE(picker.open());
    picker.open(true);
    EXPECT_FALSE(picker.open());
    EXPECT_FALSE(picker.press({40.f, 120.f}));
}

TEST(ColorPicker, ShowAlphaAddsTheAlphaStripAndChangesTheAlpha) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::ColorPicker picker{bul::Rgba::fromArgb(0x80FF0000)};
    picker.showAlpha(true);
    int     changes = 0;
    bul::Rgba last{};
    picker.onChange([&](bul::Rgba color) {
        ++changes;
        last = color;
    });
    picker.layout({0.f, 0.f, 26.f, 26.f}, theme, canvas);
    picker.open(true);

    // Alpha strip: {8, 156, 176, 8}; clicking its left edge makes it nearly clear.
    EXPECT_TRUE(picker.press({9.f, 160.f}));
    // OK row moved below the strip: y from 170 to 189, centre 179.5.
    EXPECT_TRUE(picker.press({180.f, 179.f}));
    EXPECT_EQ(changes, 1);
    EXPECT_LT(last.a, 0.05f);
}

TEST(ColorPicker, PredefineSwatchSetsTheActiveColour) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::ColorPicker picker{bul::Rgba::fromRgb(0xFF0000)};
    picker.predefine({bul::Rgba::fromRgb(0x00FF00), bul::Rgba::fromRgb(0x0000FF)});
    bul::Rgba active{};
    picker.onActiveChange([&](bul::Rgba color) { active = color; });
    int changes = 0;
    picker.onChange([&](bul::Rgba) { ++changes; });

    picker.layout({0.f, 0.f, 26.f, 26.f}, theme, canvas);
    picker.open(true);

    // With one swatch row (18 units) the square starts at y = 56; swatches at y=38.
    EXPECT_TRUE(picker.press({14.f, 44.f}));
    EXPECT_NEAR(active.r, 0.f, 0.001f);
    EXPECT_NEAR(active.g, 1.f, 0.001f);
    EXPECT_NEAR(active.b, 0.f, 0.001f);
    EXPECT_EQ(changes, 0);
}

TEST(ColorPicker, TypedHexIsParsedIntoTheActiveColour) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();
    Geometry const        g{};

    bul::ColorPicker picker;
    picker.clear(); // start empty so the field's edit text is empty
    bul::Rgba active{};
    picker.onActiveChange([&](bul::Rgba color) { active = color; });
    picker.layout({0.f, 0.f, 26.f, 26.f}, theme, canvas);
    picker.open(true);

    EXPECT_TRUE(picker.press({g.field.x + 4.f, g.field.y + 4.f}));
    EXPECT_TRUE(picker.acceptsTextInput());

    picker.textInput("#00FF0"); // one short: Enter should be ignored
    picker.key({bul::Key::Backspace, false, false});
    picker.textInput("00");
    EXPECT_EQ(active.r, 0.f);
    picker.key({bul::Key::Enter, false, false});
    EXPECT_FALSE(picker.acceptsTextInput());
    EXPECT_NEAR(active.g, 1.f, 0.001f);
    EXPECT_NEAR(active.r, 0.f, 0.001f);
}

TEST(ColorPicker, EscapeCancelsWithoutChangingTheValue) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::ColorPicker picker{bul::Rgba::fromRgb(0x112233)};
    int              changes = 0;
    picker.onChange([&](bul::Rgba) { ++changes; });

    picker.layout({0.f, 0.f, 26.f, 26.f}, theme, canvas);
    picker.open(true);
    EXPECT_TRUE(picker.key({bul::Key::Escape, false, false}));
    EXPECT_FALSE(picker.open());
    EXPECT_EQ(changes, 0);
    EXPECT_EQ(picker.value(), bul::Rgba::fromRgb(0x112233));

    // A click outside the panel also closes without committing.
    picker.open(true);
    EXPECT_FALSE(picker.press({500.f, 500.f}));
    picker.activateAt({500.f, 500.f});
    EXPECT_FALSE(picker.open());
    EXPECT_EQ(changes, 0);
}

TEST(ColorPicker, TheFieldFollowsTheActiveColourWhileDragging) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();
    Geometry const        g{};

    bul::ColorPicker picker{bul::Rgba::fromRgb(0xFF0000)};
    picker.layout({0.f, 0.f, 26.f, 26.f}, theme, canvas);
    picker.open(true);
    picker.paintOverlayContent(canvas, theme);

    auto findHex = [](bul::test::FakeCanvas const& painted) -> std::string {
        for (auto const& text : painted.texts) {
            if (!text.value.empty() && text.value.front() == '#') {
                return text.value;
            }
        }
        return {};
    };
    EXPECT_EQ(findHex(canvas), "#FF0000");

    // Dragging to the bottom-left makes the active colour black; the field at
    // the bottom must show it before anything is committed.
    EXPECT_TRUE(picker.press({g.sv.x + 1.f, g.sv.bottom() - 1.f}));
    picker.release();
    bul::test::FakeCanvas painted;
    picker.paintOverlayContent(painted, theme);
    std::string const shown = findHex(painted);
    ASSERT_EQ(shown.size(), 7u);
    EXPECT_NE(shown, "#FF0000");
    EXPECT_LT(std::stoi(shown.substr(1, 2), nullptr, 16), 16); // nearly black
    EXPECT_NEAR(picker.value().r, 1.f, 0.001f);               // still the bound value
    EXPECT_NEAR(picker.value().g, 0.f, 0.001f);

    // Entering the field shows the active hex and typing replaces it.
    EXPECT_TRUE(picker.press({g.field.x + 4.f, g.field.y + 4.f}));
    picker.textInput("#00FF00");
    picker.key({bul::Key::Enter, false, false});
    bul::test::FakeCanvas edited;
    picker.paintOverlayContent(edited, theme);
    EXPECT_EQ(findHex(edited), "#00FF00");
}

TEST(ColorPicker, SpecAndBuilderBuildThePicker) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto built = bul::spec::build(bul::spec::ColorPicker{
        .value       = bul::Rgba::fromRgb(0x112233),
        .disabled    = false,
        .size        = bul::ColorPicker::Size::Small,
        .showAlpha   = true,
        .colorFormat = bul::ColorPicker::Format::Rgb,
        .predefine   = {bul::Rgba::fromRgb(0x112233), bul::Rgba::fromRgb(0x445566)},
        .clearText   = "Reset",
        .confirmText = "Apply",
    });
    auto* fromSpec = dynamic_cast<bul::ColorPicker*>(built.get());
    ASSERT_NE(fromSpec, nullptr);
    EXPECT_EQ(fromSpec->valueText(), "rgba(17, 34, 51, 1)");
    EXPECT_TRUE(fromSpec->showAlpha());
    EXPECT_EQ(fromSpec->colorFormat(), bul::ColorPicker::Format::Rgb);
    EXPECT_EQ(fromSpec->predefine().size(), 2u);
    EXPECT_EQ(fromSpec->size(), bul::ColorPicker::Size::Small);
    EXPECT_EQ(fromSpec->measure(1000.f, theme, canvas).width, 22.f);

    bul::spec::Builder ui;
    ui.colorPicker(bul::Rgba::fromRgb(0xABCDEF), [](bul::ColorPicker& picker) {
        picker.size(bul::ColorPicker::Size::Mini);
        picker.showAlpha(true);
    });
    auto tree = ui.build();
    ASSERT_EQ(tree->children().size(), 1u);
    auto* fromBuilder = dynamic_cast<bul::ColorPicker*>(tree->children()[0]);
    ASSERT_NE(fromBuilder, nullptr);
    EXPECT_EQ(fromBuilder->value(), bul::Rgba::fromRgb(0xABCDEF));
    EXPECT_TRUE(fromBuilder->showAlpha());
    EXPECT_EQ(fromBuilder->measure(1000.f, theme, canvas).width, 18.f);
}
