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

TEST(Image, MeasuresTheTextureAndClampsToTheOfferedWidth) {
    bul::test::FakeCanvas canvas;
    canvas.imageSizes.push_back({"textures/ui/wide", {32.f, 16.f}});
    bul::Theme const theme = testTheme();

    bul::Image image{"textures/ui/wide"};
    EXPECT_FLOAT_EQ(image.measure(0.f, theme, canvas).width, 32.f);
    EXPECT_FLOAT_EQ(image.measure(0.f, theme, canvas).height, 16.f);
    EXPECT_FLOAT_EQ(image.measure(20.f, theme, canvas).width, 20.f);

    // A texture the canvas does not know falls back to the 16 unit icon square.
    bul::Image unknown{"textures/ui/nope"};
    EXPECT_FLOAT_EQ(unknown.measure(0.f, theme, canvas).width, 16.f);
    EXPECT_FLOAT_EQ(unknown.measure(0.f, theme, canvas).height, 16.f);

    // A fixed size wins over the natural one.
    bul::Image fixed{"textures/ui/wide"};
    fixed.fixedSize(40.f, 24.f);
    EXPECT_FLOAT_EQ(fixed.measure(50.f, theme, canvas).width, 40.f);
    EXPECT_FLOAT_EQ(fixed.measure(50.f, theme, canvas).height, 24.f);
}

TEST(Image, StretchFillsTheBoundsAndPassesTheTint) {
    bul::test::FakeCanvas canvas;
    canvas.imageSizes.push_back({"textures/ui/wide", {32.f, 16.f}});
    bul::Theme const theme = testTheme();

    bul::Image image{"textures/ui/wide", bul::Image::Fit::Stretch};
    image.tint(bul::Rgba::fromRgb(0x59A9FF));
    image.layout({10.f, 20.f, 40.f, 12.f}, theme, canvas);
    image.paint(canvas, theme);

    ASSERT_EQ(canvas.images.size(), 1u);
    EXPECT_EQ(canvas.images[0].source, "textures/ui/wide");
    EXPECT_FLOAT_EQ(canvas.images[0].rect.x, 10.f);
    EXPECT_FLOAT_EQ(canvas.images[0].rect.y, 20.f);
    EXPECT_FLOAT_EQ(canvas.images[0].rect.width, 40.f);
    EXPECT_FLOAT_EQ(canvas.images[0].rect.height, 12.f);
    EXPECT_EQ(canvas.images[0].tint, bul::Rgba::fromRgb(0x59A9FF));
    EXPECT_FLOAT_EQ(canvas.images[0].alpha, 1.f);
}

TEST(Image, ContainKeepsTheAspectRatioCentred) {
    bul::test::FakeCanvas canvas;
    canvas.imageSizes.push_back({"textures/ui/wide", {32.f, 16.f}});
    bul::Theme const theme = testTheme();

    bul::Image image{"textures/ui/wide"}; // Contain is the default
    image.layout({10.f, 20.f, 40.f, 40.f}, theme, canvas);
    image.paint(canvas, theme);

    ASSERT_EQ(canvas.images.size(), 1u);
    // 32x16 inside 40x40 scales by 1.25 to 40x20 and centres vertically.
    EXPECT_FLOAT_EQ(canvas.images[0].rect.x, 10.f);
    EXPECT_FLOAT_EQ(canvas.images[0].rect.y, 30.f);
    EXPECT_FLOAT_EQ(canvas.images[0].rect.width, 40.f);
    EXPECT_FLOAT_EQ(canvas.images[0].rect.height, 20.f);
}

TEST(Image, CoverCropsAtTheBounds) {
    bul::test::FakeCanvas canvas;
    canvas.imageSizes.push_back({"textures/ui/wide", {32.f, 16.f}});
    bul::Theme const theme = testTheme();

    bul::Image image{"textures/ui/wide", bul::Image::Fit::Cover};
    image.layout({10.f, 20.f, 40.f, 40.f}, theme, canvas);
    image.paint(canvas, theme);

    ASSERT_EQ(canvas.images.size(), 1u);
    // 32x16 inside 40x40 scales by 2.5 to 80x40 and overhangs on both sides.
    EXPECT_FLOAT_EQ(canvas.images[0].rect.x, -10.f);
    EXPECT_FLOAT_EQ(canvas.images[0].rect.y, 20.f);
    EXPECT_FLOAT_EQ(canvas.images[0].rect.width, 80.f);
    EXPECT_FLOAT_EQ(canvas.images[0].rect.height, 40.f);
    // The overhang is clipped to the widget's bounds.
    ASSERT_EQ(canvas.clipPushes.size(), 1u);
    EXPECT_FLOAT_EQ(canvas.clipPushes[0].x, 10.f);
    EXPECT_FLOAT_EQ(canvas.clipPushes[0].width, 40.f);
    EXPECT_TRUE(canvas.clips.empty());
}

TEST(Image, EmptySourceDrawsNothing) {
    bul::test::FakeCanvas canvas;
    bul::Theme const theme = testTheme();

    bul::Image image;
    image.layout({0.f, 0.f, 40.f, 40.f}, theme, canvas);
    image.paint(canvas, theme);
    EXPECT_TRUE(canvas.images.empty());
}

TEST(Image, PassesALocalFilePathThroughToTheCanvas) {
    bul::test::FakeCanvas canvas;
    canvas.imageSizes.push_back({"C:/pics/banner.png", {64.f, 32.f}});
    bul::Theme const theme = testTheme();

    bul::Image picture{"C:/pics/banner.png", bul::Image::Fit::Stretch};
    EXPECT_FLOAT_EQ(picture.measure(0.f, theme, canvas).width, 64.f);
    EXPECT_FLOAT_EQ(picture.measure(0.f, theme, canvas).height, 32.f);

    picture.layout({0.f, 0.f, 80.f, 40.f}, theme, canvas);
    picture.paint(canvas, theme);
    ASSERT_EQ(canvas.images.size(), 1u);
    EXPECT_EQ(canvas.images[0].source, "C:/pics/banner.png");
    EXPECT_FLOAT_EQ(canvas.images[0].rect.width, 80.f);
    EXPECT_FLOAT_EQ(canvas.images[0].rect.height, 40.f);
}

TEST(Image, JoinsSpecTreesAndTheBuilder) {
    bul::test::FakeCanvas canvas;
    bul::Theme const theme = testTheme();
    canvas.imageSizes.push_back({"textures/ui/heart", {16.f, 16.f}});

    auto fromNode = bul::spec::build(bul::spec::Image{
        .source = "textures/ui/heart",
        .fit    = bul::Image::Fit::Stretch,
        .tint   = bul::Rgba::fromRgb(0xFF0000),
    });
    auto* nodeImage = dynamic_cast<bul::Image*>(fromNode.get());
    ASSERT_NE(nodeImage, nullptr);
    EXPECT_EQ(nodeImage->source(), "textures/ui/heart");
    EXPECT_EQ(nodeImage->fit(), bul::Image::Fit::Stretch);
    EXPECT_EQ(nodeImage->tint(), bul::Rgba::fromRgb(0xFF0000));

    bul::spec::Builder ui;
    ui.image("textures/ui/heart", [](bul::Image& image) { image.fixedSize(32.f, 32.f); });
    auto tree = ui.build();
    ASSERT_EQ(tree->children().size(), 1u);
    auto* built = dynamic_cast<bul::Image*>(tree->children()[0]);
    ASSERT_NE(built, nullptr);
    EXPECT_EQ(built->source(), "textures/ui/heart");
    EXPECT_FLOAT_EQ(built->measure(100.f, theme, canvas).width, 32.f);
}
