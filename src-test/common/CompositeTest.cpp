#include "gtest/gtest.h"

#include <memory>
#include <string>

#include "FakeCanvas.h"

#include "bul/Theme.h"
#include "bul/Widget.h"

namespace {

[[nodiscard]] bul::Theme testTheme() {
    bul::Theme theme = bul::Theme::neutral();
    theme.fontScale  = 1.f;
    return theme;
}

} // namespace

TEST(Composite, ForwardsMeasureLayoutAndPaintToItsContent) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto column = std::make_unique<bul::Stack>(bul::Stack::Direction::Vertical);
    column->add(std::make_unique<bul::Label>("Hello"));
    column->add(std::make_unique<bul::Button>("Go", [] {}));
    bul::Widget* const content = column.get();

    bul::Composite composite;
    composite.content(std::move(column));
    EXPECT_EQ(composite.content(), content);
    ASSERT_EQ(composite.children().size(), 1u);
    EXPECT_EQ(composite.children()[0], content);

    bul::Size const size = composite.measure(200.f, theme, canvas);
    EXPECT_GT(size.width, 0.f);
    EXPECT_GT(size.height, 0.f);

    composite.layout({0.f, 0.f, size.width, size.height}, theme, canvas);
    EXPECT_EQ(content->bounds().width, size.width);
    EXPECT_EQ(content->bounds().height, size.height);

    composite.paint(canvas, theme);
    ASSERT_FALSE(canvas.texts.empty());
    EXPECT_EQ(canvas.texts[0].value, "Hello");
}

TEST(Composite, RoutesThePointerAndClicksToTheChildControl) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    int clicked = 0;
    auto row = std::make_unique<bul::Stack>(bul::Stack::Direction::Horizontal);
    row->add(std::make_unique<bul::Button>("Go", [&clicked] { ++clicked; }));

    bul::Composite composite;
    composite.content(std::move(row));
    bul::Size const size = composite.measure(200.f, theme, canvas);
    composite.layout({0.f, 0.f, size.width, size.height}, theme, canvas);

    bul::Widget* hit = composite.hitTest({2.f, size.height / 2.f});
    auto*        button = dynamic_cast<bul::Button*>(hit);
    ASSERT_NE(button, nullptr);
    button->notifyClick({2.f, size.height / 2.f});
    EXPECT_EQ(clicked, 1);

    EXPECT_EQ(composite.hitTest({500.f, 500.f}), nullptr);
}

TEST(Composite, ForwardsTheWheel) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    class Block final : public bul::Widget {
    public:
        [[nodiscard]] bul::Size measureContent(float, bul::Theme const&, bul::Canvas const&) const override {
            return {80.f, 300.f};
        }
        void paintContent(bul::Canvas&, bul::Theme const&) const override {}
    };

    auto view = std::make_unique<bul::ScrollView>();
    view->viewport(100.f);
    view->wheelStep(20.f);
    view->content(std::make_unique<Block>());
    bul::ScrollView* const raw = view.get();

    bul::Composite composite;
    composite.content(std::move(view));
    view = nullptr;
    bul::Size const size = composite.measure(200.f, theme, canvas);
    composite.layout({0.f, 0.f, 200.f, 100.f}, theme, canvas);
    EXPECT_GT(size.width, 0.f);

    EXPECT_TRUE(composite.wheel({10.f, 10.f}, 1.f));
    EXPECT_EQ(raw->offset(), 20.f);
}

TEST(Composite, WithoutContentMeasuresEmpty) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::Composite composite;
    EXPECT_EQ(composite.content(), nullptr);
    EXPECT_TRUE(composite.children().empty());
    bul::Size const size = composite.measure(100.f, theme, canvas);
    EXPECT_EQ(size.width, 0.f);
    EXPECT_EQ(size.height, 0.f);
    EXPECT_EQ(composite.hitTest({1.f, 1.f}), nullptr);
}
