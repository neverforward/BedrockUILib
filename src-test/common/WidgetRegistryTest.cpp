#include "gtest/gtest.h"

#include <algorithm>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "FakeCanvas.h"

#include "bul/Spec.h"
#include "bul/SpecBuilder.h"
#include "bul/StyleSheet.h"
#include "bul/Theme.h"
#include "bul/Widget.h"

namespace {

/// A custom widget written the way a consumer mod would: subclass `Widget`,
/// override the type name, the desired size and the drawing.
class Gauge final : public bul::Widget {
public:
    static constexpr std::string_view kTypeName{"TestGauge"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    Gauge& value(float next) noexcept {
        mValue = next;
        return *this;
    }

    [[nodiscard]] bul::Size measureContent(float, bul::Theme const&, bul::Canvas const&) const override {
        return {60.f, 8.f};
    }

    void paintContent(bul::Canvas& canvas, bul::Theme const& theme) const override {
        bul::Widget::paintBox(canvas, bounds(), 2.f, theme.panel, 1.f, 1.f);
        bul::Rect const bar{
            bounds().x + 1.f,
            bounds().y + 1.f,
            (bounds().width - 2.f) * mValue,
            bounds().height - 2.f,
        };
        canvas.fill(bar, theme.accent, 1.f);
    }

private:
    float mValue{0.5f};
};

[[nodiscard]] bul::Theme testTheme() {
    bul::Theme theme = bul::Theme::neutral();
    theme.fontScale  = 1.f;
    return theme;
}

/// Removes a registration even when an assertion fails first.
struct RegistrationGuard {
    std::string name;

    explicit RegistrationGuard(std::string value) : name(std::move(value)) {}
    ~RegistrationGuard() { bul::unregisterWidget(name); }
};

} // namespace

TEST(WidgetRegistry, RegistersCreatesAndRemovesByName) {
    RegistrationGuard guard{"TestGauge"};

    EXPECT_TRUE(bul::registerWidget<Gauge>("TestGauge"));
    EXPECT_TRUE(bul::isWidgetRegistered("TestGauge"));

    auto created = bul::createWidget("TestGauge");
    ASSERT_NE(created, nullptr);
    EXPECT_NE(dynamic_cast<Gauge*>(created.get()), nullptr);

    auto const names = bul::registeredWidgets();
    EXPECT_NE(std::find(names.begin(), names.end(), "TestGauge"), names.end());

    EXPECT_TRUE(bul::unregisterWidget("TestGauge"));
    EXPECT_FALSE(bul::isWidgetRegistered("TestGauge"));
    EXPECT_EQ(bul::createWidget("TestGauge"), nullptr);
    EXPECT_FALSE(bul::unregisterWidget("TestGauge"));
}

TEST(WidgetRegistry, RejectsEmptyNamesDuplicatesAndEmptyFactories) {
    RegistrationGuard guard{"TestGaugeDup"};

    EXPECT_FALSE(bul::registerWidget("", [] { return std::make_unique<Gauge>(); }));
    EXPECT_FALSE(bul::registerWidget("TestGaugeEmptyFactory", {}));

    EXPECT_TRUE(bul::registerWidget("TestGaugeDup", [] { return std::make_unique<Gauge>(); }));
    EXPECT_FALSE(bul::registerWidget("TestGaugeDup", [] { return std::make_unique<Gauge>(); }));
    EXPECT_TRUE(bul::unregisterWidget("TestGaugeDup"));
    EXPECT_TRUE(bul::registerWidget("TestGaugeDup", [] { return std::make_unique<Gauge>(); }));
}

TEST(WidgetRegistry, StyleRulesSelectACustomTypeByName) {
    RegistrationGuard guard{"TestGauge"};
    ASSERT_TRUE(bul::registerWidget<Gauge>("TestGauge"));

    bul::StyleSheet sheet;
    sheet.type("TestGauge").set({
        .backgroundColor = bul::Rgba::fromRgb(0x112233),
        .accentColor     = bul::Rgba::fromRgb(0xFF8800),
    });

    auto gauge = std::make_unique<Gauge>();
    bul::Style const style = sheet.styleFor(*gauge);
    EXPECT_EQ(style.backgroundColor, bul::Rgba::fromRgb(0x112233));
    EXPECT_EQ(style.accentColor, bul::Rgba::fromRgb(0xFF8800));
}

TEST(WidgetRegistry, SpecBuilderCreatesTheRegisteredType) {
    RegistrationGuard guard{"TestGauge"};
    ASSERT_TRUE(bul::registerWidget<Gauge>("TestGauge"));

    bul::spec::Builder ui;
    ui.custom("TestGauge", [](bul::Widget& widget) { widget.fixedSize(48.f, 10.f); });
    auto tree = ui.build();
    ASSERT_EQ(tree->children().size(), 1u);

    auto* gauge = dynamic_cast<Gauge*>(tree->children()[0]);
    ASSERT_NE(gauge, nullptr);

    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();
    EXPECT_FLOAT_EQ(gauge->measure(100.f, theme, canvas).width, 48.f);

    gauge->layout({0.f, 0.f, 48.f, 10.f}, theme, canvas);
    gauge->paint(canvas, theme);
    EXPECT_FALSE(canvas.fills.empty());
}

TEST(WidgetRegistry, StructTreeCustomNodeBuildsTheWidget) {
    RegistrationGuard guard{"TestGauge"};
    ASSERT_TRUE(bul::registerWidget<Gauge>("TestGauge"));

    auto root = bul::spec::build(bul::spec::Stack{.children = {bul::spec::custom("TestGauge")}});
    ASSERT_NE(root, nullptr);
    ASSERT_EQ(root->children().size(), 1u);
    EXPECT_NE(dynamic_cast<Gauge*>(root->children()[0]), nullptr);
    EXPECT_EQ(root->children()[0]->typeName(), "TestGauge");
}

TEST(WidgetRegistry, UnknownTypeIsIgnoredEverywhere) {
    EXPECT_EQ(bul::createWidget("NoSuchWidget"), nullptr);

    bul::spec::Builder ui;
    ui.id("missing").custom("NoSuchWidget");
    ui.label("after");
    auto tree = ui.build();
    ASSERT_EQ(tree->children().size(), 1u);
    EXPECT_EQ(tree->children()[0]->typeName(), "Label");
    EXPECT_TRUE(tree->children()[0]->id().empty()); // the pending id did not leak

    auto root = bul::spec::build(bul::spec::Stack{.children = {bul::spec::custom("NoSuchWidget")}});
    ASSERT_NE(root, nullptr);
    EXPECT_TRUE(root->children().empty());
}
