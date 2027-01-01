// Demo gallery for the widget kit.
//
// This is the demo as documentation: build a widget tree and ask the library for
// a modal window. The gallery is a tiny router written with the public widgets
// only -- a home screen lists the components, each entry opens its own page, and
// every page is short enough to read as the reference for that component.

#include "bul/demo/DemoPanel.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "ll/api/event/EventBus.h"
#include "ll/api/event/client/ClientJoinLevelEvent.h"
#include "ll/api/event/input/KeyInputEvent.h"
#include "ll/api/i18n/I18n.h"

#include "bul/MessageBox.h"
#include "bul/Modal.h"
#include "bul/Spec.h"
#include "bul/SpecBuilder.h"
#include "bul/StyleSheet.h"
#include "bul/Theme.h"
#include "bul/Widget.h"
#include "mod/Mod.h"

using namespace ll::literals;

namespace bul::demo {

namespace {

// mc/deps/input/Keyboard.h: F6 = 117.
constexpr int kToggleKeyCode = 117;

ll::event::ListenerPtr gKeyListener;
ll::event::ListenerPtr gJoinListener;

[[nodiscard]] ll::io::Logger& log() { return BedrockUILib::getInstance().getSelf().getLogger(); }

enum class Page : std::size_t {
    Home        = 0,
    Buttons     = 1,
    Input       = 2,
    Select      = 3,
    Checkbox    = 4,
    Radio       = 5,
    Text        = 6,
    Widget      = 7,
    Switch      = 8,
    Spec        = 9,
    Style       = 10,
    Grid        = 11,
    Table       = 12,
    Scroll      = 13,
    Badge       = 14,
    FormField   = 15,
    Slider      = 16,
    Image       = 17,
    Custom      = 18,
    Router      = 19,
    Breadcrumb  = 20,
    Link        = 21,
    ColorPicker = 22,
    MessageBox  = 23,
    NavMenu     = 24,
    Tooltip     = 25,
    Tabs        = 26,
    Collapse    = 27
};

/// The gallery's router: one page is live at a time and the widget protocol is
/// forwarded to it. Keeping it in the demo leaves the library free of navigation
/// policy, and writing it with the public widgets doubles as an example of a
/// custom container.
/// A component the kit does not know; it joins builder trees through `ui.add`.
class Divider : public Widget {
public:
    [[nodiscard]] std::string_view typeName() const noexcept override { return "Divider"; }

    [[nodiscard]] Size measureContent(float, Theme const&, Canvas const&) const override { return {0.f, 1.f}; }
    void               paintContent(Canvas& canvas, Theme const& theme) const override {
        canvas.fill(bounds(), theme.panelBorder, 1.f);
    }
};

/// A custom widget written the way a consumer mod would: inherit `Widget`,
/// override the type name, the desired size and the drawing, then register it.
/// It draws a rounded track with an accent bar for its value.
class Gauge : public Widget {
public:
    explicit Gauge(float value = 0.5f) noexcept : mValue(value) {}

    [[nodiscard]] std::string_view typeName() const noexcept override { return "Gauge"; }

    Gauge& value(float next) noexcept {
        mValue = next;
        return *this;
    }

    [[nodiscard]] Size measureContent(float, Theme const&, Canvas const&) const override { return {80.f, 8.f}; }

    void paintContent(Canvas& canvas, Theme const& theme) const override {
        Rect const box = bounds();
        Widget::paintBox(canvas, box, 2.f, theme.panel, 1.f, 1.f);
        Rect const bar{box.x + 1.f, box.y + 1.f, (box.width - 2.f) * mValue, box.height - 2.f};
        canvas.fill(bar, theme.accent, 1.f);
    }

private:
    float mValue{0.5f};
};

/// A subclass of a built-in control: inherits `Button`, keeps its drawing, and
/// adds an accent stripe at the left edge.
class AccentButton : public Button {
public:
    using Button::Button;

    [[nodiscard]] std::string_view typeName() const noexcept override { return "AccentButton"; }

    void paintContent(Canvas& canvas, Theme const& theme) const override {
        Button::paintContent(canvas, theme);
        Rect const box = bounds();
        canvas.fill({box.x, box.y, 3.f, box.height}, theme.accent, 1.f);
    }
};
class GalleryRouter final : public Widget {
public:
    GalleryRouter() = default;

    GalleryRouter& add(std::unique_ptr<Widget> page) {
        page->setParent(this);
        mPages.push_back(std::move(page));
        return *this;
    }

    [[nodiscard]] std::vector<Widget*> children() const override {
        if (mCurrent < mPages.size()) {
            return {mPages[mCurrent].get()};
        }
        return {};
    }

    void show(std::size_t index) noexcept {
        if (index < mPages.size()) {
            mCurrent = index;
        }
    }

    [[nodiscard]] Size measureContent(float availableWidth, Theme const& theme, Canvas const& canvas) const override {
        return mPages[mCurrent]->measure(availableWidth, theme, canvas);
    }

    void layout(Rect const& outer, Theme const& theme, Canvas const& canvas) override {
        Widget::layout(outer, theme, canvas);
        mPages[mCurrent]->layout(mBounds, theme, canvas);
    }

    void paintContent(Canvas& canvas, Theme const& theme) const override { mPages[mCurrent]->paint(canvas, theme); }

    [[nodiscard]] Widget* hitTest(Point point) override {
        if (Widget* hit = mPages[mCurrent]->hitTest(point)) {
            return hit;
        }
        return mBounds.contains(point) ? this : nullptr;
    }

    void setControlState(ControlState const& state) override { mPages[mCurrent]->setControlState(state); }

    void collectFocusables(std::vector<Widget*>& out) override { mPages[mCurrent]->collectFocusables(out); }

    void collectOverlays(std::vector<Widget*>& out) override { mPages[mCurrent]->collectOverlays(out); }

    [[nodiscard]] bool wheel(Point point, float delta) override { return mPages[mCurrent]->wheel(point, delta); }

    [[nodiscard]] bool wheelX(Point point, float delta) override { return mPages[mCurrent]->wheelX(point, delta); }

private:
    std::vector<std::unique_ptr<Widget>> mPages{};
    std::size_t                          mCurrent{};
};

// ---------------------------------------------------------------- tiny layout DSL

[[nodiscard]] std::unique_ptr<Stack> row(float gap = 6.f) {
    auto stack = std::make_unique<Stack>(Stack::Direction::Horizontal);
    stack->gap(gap);
    return stack;
}

[[nodiscard]] std::unique_ptr<Stack> column(float gap = 6.f) {
    auto stack = std::make_unique<Stack>(Stack::Direction::Vertical);
    stack->gap(gap);
    return stack;
}

/// The small muted line used for explanations.
[[nodiscard]] std::unique_ptr<Label> caption(std::string text) {
    auto label = std::make_unique<Label>(std::move(text), 0.85f);
    label->muted();
    return label;
}

/// A page: title, one-line explanation, body, and the Back / Close footer.
///
/// The page is wrapped in a scroll view: the modal clamps its window height to
/// the screen, and without the scroll view a page taller than that was simply
/// cut off. A page that fits keeps its natural height and shows no scrollbar.
[[nodiscard]] std::unique_ptr<Widget>
page(std::string title, std::string intro, std::unique_ptr<Widget> body, std::function<void()> back) {
    auto content = column(8.f);
    content->add(std::make_unique<Label>(std::move(title), 1.2f));
    content->add(caption(std::move(intro)));
    content->add(std::move(body));

    auto actions = row(8.f);
    if (back) {
        auto backButton = std::make_unique<Button>("Back", back);
        backButton->type(Button::Type::Outline);
        actions->add(std::move(backButton));
    }
    actions->add(std::make_unique<Button>("Close", [] { closeModal(); }));
    content->add(std::move(actions));

    auto view = std::make_unique<ScrollView>();
    view->content(std::move(content));
    return view;
}

// --------------------------------------------------------------------- home page

[[nodiscard]] std::unique_ptr<Widget> homePage(std::function<void(std::size_t)> navigate) {
    auto body        = column(8.f);
    auto entryButton = [&navigate](char const* text, Page target) {
        auto button =
            std::make_unique<Button>(text, [navigate, target] { navigate(static_cast<std::size_t>(target)); });
        button->type(Button::Type::Outline);
        return button;
    };
    auto section = [&body, &entryButton](char const* title, std::vector<std::pair<char const*, Page>> const& entries) {
        body->add(caption(title));
        auto grid = std::make_unique<Grid>(4);
        grid->gap(8.f);
        for (auto const& [text, target] : entries) {
            grid->add(entryButton(text, target));
        }
        body->add(std::move(grid));
    };

    section(
        "Form controls",
        {
            {"Input",       Page::Input      },
            {"Field",       Page::FormField  },
            {"Select",      Page::Select     },
            {"Checkbox",    Page::Checkbox   },
            {"Radio",       Page::Radio      },
            {"Switch",      Page::Switch     },
            {"Slider",      Page::Slider     },
            {"ColorPicker", Page::ColorPicker},
    }
    );
    section(
        "Display",
        {
            {"Buttons", Page::Buttons},
            {"Badge",   Page::Badge  },
            {"Label",   Page::Text   },
            {"Image",   Page::Image  },
            {"Widget",  Page::Widget },
            {"Custom",  Page::Custom },
            {"Collapse", Page::Collapse},
    }
    );
    section(
        "Navigation & overlays",
        {
            {"Router",     Page::Router    },
            {"Breadcrumb", Page::Breadcrumb},
            {"Link",       Page::Link      },
            {"NavMenu",    Page::NavMenu   },
            {"MessageBox", Page::MessageBox},
            {"Tooltip",    Page::Tooltip   },
            {"Tabs",       Page::Tabs      },
    }
    );
    section(
        "Reference",
        {
            {"Spec",   Page::Spec  },
            {"Style",  Page::Style },
            {"Grid",   Page::Grid  },
            {"Table",  Page::Table },
            {"Scroll", Page::Scroll},
    }
    );
    return page("BedrockUILib", "A native widget kit. Pick a component.", std::move(body), {});
}

// ------------------------------------------------------------------- button page

[[nodiscard]] std::unique_ptr<Widget> buttonsPage(std::function<void()> back) {
    auto body = column(6.f);

    body->add(caption("type: the surface and text colour of the action"));
    auto types   = row(5.f);
    auto addType = [&types](char const* text, Button::Type type) {
        auto button = std::make_unique<Button>(text, [text] { log().debug("demo: button '{}' pressed", text); });
        button->type(type).size(Button::Size::Small);
        types->add(std::move(button));
    };
    addType("default", Button::Type::Default);
    addType("secondary", Button::Type::Secondary);
    addType("destructive", Button::Type::Destructive);
    addType("outline", Button::Type::Outline);
    addType("link", Button::Type::Link);
    body->add(std::move(types));

    body->add(caption("size: text scale and padding only"));
    auto sizes   = row(5.f);
    auto addSize = [&sizes](char const* text, Button::Size size) {
        auto button = std::make_unique<Button>(text, [text] { log().debug("demo: button '{}' pressed", text); });
        button->size(size);
        sizes->add(std::move(button));
    };
    addSize("xs", Button::Size::XSmall);
    addSize("sml", Button::Size::Small);
    addSize("default", Button::Size::Default);
    addSize("lg", Button::Size::Large);
    body->add(std::move(sizes));

    body->add(caption("disabled: dimmed, and a click does nothing"));
    auto disabled    = row(5.f);
    auto addDisabled = [&disabled](char const* text, Button::Type type) {
        auto button = std::make_unique<Button>(text);
        button->type(type);
        button->disabled(true);
        disabled->add(std::move(button));
    };
    addDisabled("default", Button::Type::Default);
    addDisabled("outline", Button::Type::Outline);
    addDisabled("link", Button::Type::Link);
    body->add(std::move(disabled));

    return page("Buttons", "type picks the surface, size picks the padding.", std::move(body), back);
}

// -------------------------------------------------------------------- input page

/// Field with a label, an input and a hint (the basic composition).
[[nodiscard]] std::unique_ptr<Field> basicField() {
    auto field = std::make_unique<Field>();
    field->label("Email");

    auto input = std::make_unique<Input>();
    input->placeholder("you@example.com");
    input->onChange([](std::string const& value) { log().debug("demo: email='{}'", value); });
    field->control(std::move(input));

    field->description("Shown under the input.");
    return field;
}

/// Same field with the disabled attribute on the field and the input.
[[nodiscard]] std::unique_ptr<Field> disabledField() {
    auto field = std::make_unique<Field>();
    field->label("Email");
    field->disabled(true);

    auto input = std::make_unique<Input>();
    input->placeholder("you@example.com");
    input->disabled(true);
    field->control(std::move(input));
    return field;
}

/// The validator: red while the check fails, normal as soon as it passes.
[[nodiscard]] std::unique_ptr<Field> validatedField() {
    auto field = std::make_unique<Field>();
    field->label("Email");

    auto input = std::make_unique<Input>();
    input->placeholder("you@example.com");
    input->validator([](std::string const& value) { return value.find('@') != std::string::npos; });
    field->control(std::move(input));

    field->description("Red until it contains @.");
    return field;
}

/// The required attribute: the label grows a marker.
[[nodiscard]] std::unique_ptr<Field> requiredField() {
    auto field = std::make_unique<Field>();
    field->label("Email");
    field->required(true);

    auto input = std::make_unique<Input>();
    input->placeholder("you@example.com");
    input->required(true);
    field->control(std::move(input));
    return field;
}

/// A badge inside the label, marking the field as recommended.
[[nodiscard]] std::unique_ptr<Field> badgeField() {
    auto field = std::make_unique<Field>();

    auto label = std::make_unique<FieldLabel>("Password");
    label->badge(std::make_unique<Badge>("Recommended", Badge::Variant::Secondary));
    field->label(std::move(label));

    auto input = std::make_unique<Input>();
    input->kind(Input::Kind::Password);
    input->placeholder("Password");
    field->control(std::move(input));
    return field;
}

/// A file input: the host opens the native dialog and the widget shows the name.
[[nodiscard]] std::unique_ptr<Field> fileField() {
    auto field = std::make_unique<Field>();
    field->label("Picture");

    auto input = std::make_unique<Input>();
    input->kind(Input::Kind::File);
    input->onChoose([](std::string const& path) { log().debug("demo: file chosen '{}'", path); });
    field->control(std::move(input));

    field->description("Select a picture to upload.");
    return field;
}

/// Inline search: a horizontal field with the input and a button in one row.
[[nodiscard]] std::unique_ptr<Field> searchField() {
    auto field = std::make_unique<Field>();
    field->orientation(Field::Orientation::Horizontal);
    field->label("Search");

    auto content = row(6.f);
    auto input   = std::make_unique<Input>();
    input->kind(Input::Kind::Search);
    input->placeholder("Search the components...");
    auto* raw = input.get();
    input->onSubmit([](std::string const& value) { log().debug("demo: search submitted '{}'", value); });
    content->add(std::move(input), 1.f); // the input takes the room the button leaves
    content->add(std::make_unique<Button>("Submit", [raw] {
        log().debug("demo: search button pressed, value='{}'", raw->value());
    }));
    field->control(std::move(content));
    return field;
}

[[nodiscard]] std::unique_ptr<Widget> inputPage(std::function<void()> back) {
    auto body = column(8.f);

    // Two columns keep the gallery inside the modal's height limit.
    auto grid = row(10.f);
    auto left = column(8.f);
    left->add(basicField());
    left->add(disabledField());
    left->add(badgeField());
    auto right = column(8.f);
    right->add(validatedField());
    right->add(requiredField());
    right->add(fileField());
    grid->add(std::move(left), 1.f);
    grid->add(std::move(right), 1.f);
    body->add(std::move(grid));

    body->add(searchField());
    return page("Input", "Label, control, hint; states are field attributes.", std::move(body), back);
}

// ------------------------------------------------------------------- select page

/// Select.Value starts empty and shows the placeholder until an option is picked.
[[nodiscard]] std::unique_ptr<Field> fruitField() {
    auto field = std::make_unique<Field>();
    field->label("Fruit");

    auto select = std::make_unique<Select>();
    select->placeholder("Choose a fruit");
    select->item("apple", "Apple");
    select->item("banana", "Banana");
    select->item("cherry", "Cherry");
    select->item("durian", "Durian (out of stock)", true);
    select->onValueChange([](std::string const& value) { log().debug("demo: fruit='{}'", value); });
    field->control(std::move(select));

    field->description("Esc or outside click.");
    return field;
}

/// A preset value: the trigger shows the label of the matching item.
[[nodiscard]] std::unique_ptr<Field> themeField() {
    auto field = std::make_unique<Field>();
    field->label("Theme");

    auto select = std::make_unique<Select>();
    select->value("dark");
    select->item("light", "Light");
    select->item("dark", "Dark");
    select->item("system", "System");
    field->control(std::move(select));
    return field;
}

/// The field's disabled attribute reaches the control through setControlState.
[[nodiscard]] std::unique_ptr<Field> disabledSelectField() {
    auto field = std::make_unique<Field>();
    field->label("Disabled");
    field->disabled(true);

    auto select = std::make_unique<Select>();
    select->placeholder("Not available");
    select->item("one", "One");
    field->control(std::move(select));
    return field;
}

/// Required is a field attribute; the select only carries the flag.
[[nodiscard]] std::unique_ptr<Field> requiredSelectField() {
    auto field = std::make_unique<Field>();
    field->label("Required");
    field->required(true);

    auto select = std::make_unique<Select>();
    select->placeholder("Pick one");
    select->item("one", "One");
    select->item("two", "Two");
    field->control(std::move(select));
    return field;
}

[[nodiscard]] std::unique_ptr<Widget> selectPage(std::function<void()> back) {
    auto grid = row(10.f);
    auto left = column(8.f);
    left->add(fruitField());
    left->add(disabledSelectField());
    auto right = column(8.f);
    right->add(themeField());
    right->add(requiredSelectField());
    grid->add(std::move(left), 1.f);
    grid->add(std::move(right), 1.f);

    auto body = column(8.f);
    body->add(std::move(grid));
    return page("Select", "One value from a list, opened over the form.", std::move(body), back);
}

// ---------------------------------------------------------------- checkbox page

[[nodiscard]] std::unique_ptr<Checkbox> makeCheckbox(std::string text, bool checked = false) {
    auto box = std::make_unique<Checkbox>();
    box->text(std::move(text));
    box->checked(checked);
    return box;
}

[[nodiscard]] std::unique_ptr<Widget> checkboxPage(std::function<void()> back) {
    auto left = column(8.f);
    {
        auto basic = makeCheckbox("Accept terms");
        basic->onCheckedChange([](bool value) { log().debug("demo: accepted={}", value); });
        left->add(std::move(basic));
        left->add(makeCheckbox("Remember me", true));
        auto mixed = makeCheckbox("Select all");
        mixed->indeterminate(true);
        left->add(std::move(mixed));
    }

    auto right = column(8.f);
    {
        auto field = std::make_unique<Field>();
        field->label("Notifications");
        field->invalid(true);
        field->control(makeCheckbox("Email me"));
        field->description("Field invalid is red.");
        right->add(std::move(field));
    }
    {
        auto field = std::make_unique<Field>();
        field->label("Disabled");
        auto boxes = row(8.f);
        auto off   = makeCheckbox("Off");
        off->disabled(true);
        auto on = makeCheckbox("On", true);
        on->disabled(true);
        boxes->add(std::move(off));
        boxes->add(std::move(on));
        field->control(std::move(boxes));
        right->add(std::move(field));
    }
    {
        auto field = std::make_unique<Field>();
        field->label("Terms");
        field->required(true);
        field->control(makeCheckbox("I agree"));
        right->add(std::move(field));
    }

    auto grid = row(10.f);
    grid->add(std::move(left), 1.f);
    grid->add(std::move(right), 1.f);

    auto body = column(8.f);
    body->add(std::move(grid));
    return page("Checkbox", "A checkbox with an inline label; three states.", std::move(body), back);
}

// -------------------------------------------------------------------- radio page

[[nodiscard]] std::unique_ptr<Field> planField() {
    auto field = std::make_unique<Field>();
    field->label("Plan");
    auto group = std::make_unique<RadioGroup>();
    group->add("starter", "Starter");
    group->add("pro", "Pro");
    group->add("team", "Team");
    group->onValueChange([](std::string const& value) { log().debug("demo: plan='{}'", value); });
    field->control(std::move(group));
    field->description("Arrow keys move.");
    return field;
}

[[nodiscard]] std::unique_ptr<Field> layoutRadioField() {
    auto field = std::make_unique<Field>();
    field->label("Layout");
    auto group = std::make_unique<RadioGroup>();
    group->direction(Stack::Direction::Horizontal);
    group->add("compact", "Compact");
    group->add("comfortable", "Comfortable");
    field->control(std::move(group));
    return field;
}

[[nodiscard]] std::unique_ptr<Field> invalidRadioField() {
    auto field = std::make_unique<Field>();
    field->label("Notifications");
    field->invalid(true);
    auto group = std::make_unique<RadioGroup>();
    group->add("daily", "Daily");
    group->add("weekly", "Weekly");
    field->control(std::move(group));
    field->description("Field invalid is red.");
    return field;
}

[[nodiscard]] std::unique_ptr<Field> disabledRadioField() {
    auto field = std::make_unique<Field>();
    field->label("Disabled");
    field->disabled(true);
    auto group = std::make_unique<RadioGroup>();
    group->add("on", "On");
    group->add("off", "Off");
    field->control(std::move(group));
    return field;
}

[[nodiscard]] std::unique_ptr<Field> requiredRadioField() {
    auto field = std::make_unique<Field>();
    field->label("Terms");
    field->required(true);
    auto group = std::make_unique<RadioGroup>();
    group->add("accept", "Accept");
    group->add("decline", "Decline");
    field->control(std::move(group));
    return field;
}

[[nodiscard]] std::unique_ptr<Widget> radioPage(std::function<void()> back) {
    auto grid = row(10.f);
    auto left = column(8.f);
    left->add(planField());
    left->add(layoutRadioField());
    auto right = column(8.f);
    right->add(invalidRadioField());
    right->add(disabledRadioField());
    right->add(requiredRadioField());
    grid->add(std::move(left), 1.f);
    grid->add(std::move(right), 1.f);

    auto body = column(8.f);
    body->add(std::move(grid));
    return page("Radio", "One option out of a group; the dot marks it.", std::move(body), back);
}

// --------------------------------------------------------------------- text page

[[nodiscard]] std::unique_ptr<Widget> textPage(std::function<void()> back) {
    auto left = column(6.f);
    left->add(caption("size"));
    {
        auto small = std::make_unique<Label>("Small caption", 0.85f);
        small->muted();
        left->add(std::move(small));
    }
    left->add(std::make_unique<Label>("Body text"));
    left->add(std::make_unique<Label>("Section title", 1.2f));
    left->add(std::make_unique<Label>("Display", 1.6f));

    auto right = column(6.f);
    right->add(caption("align"));
    right->add(std::make_unique<Label>("Left", 1.f, Align::Left));
    right->add(std::make_unique<Label>("Center", 1.f, Align::Center));
    right->add(std::make_unique<Label>("Right", 1.f, Align::Right));

    auto grid = row(10.f);
    grid->add(std::move(left), 1.f);
    grid->add(std::move(right), 1.f);

    auto colorBlock = column(6.f);
    colorBlock->add(caption("color"));
    {
        auto colorRow = row(10.f);
        auto accent   = std::make_unique<Label>("Accent");
        accent->color(Theme::neutral().accent);
        colorRow->add(std::move(accent));
        auto danger = std::make_unique<Label>("Invalid");
        danger->color(Theme::neutral().invalid);
        colorRow->add(std::move(danger));
        auto success = std::make_unique<Label>("Success");
        success->color(Rgba::fromRgb(0x46A758));
        colorRow->add(std::move(success));
        colorBlock->add(std::move(colorRow));
    }

    auto wrapRow = row(10.f);
    auto english = column(6.f);
    english->add(caption("wrap: spaces"));
    {
        auto sentence =
            std::make_unique<Label>("Word wrap breaks the text at spaces, so a long sentence stays inside its column.");
        sentence->wrap(true);
        sentence->maxWidth(120.f);
        english->add(std::move(sentence));
    }
    auto chinese = column(6.f);
    chinese->add(caption("wrap: CJK"));
    {
        auto sentence = std::make_unique<Label>("中文没有空格，换行会在任意两个字之间断开，避免整段溢出。");
        sentence->wrap(true);
        sentence->maxWidth(120.f);
        chinese->add(std::move(sentence));
    }
    wrapRow->add(std::move(english), 1.f);
    wrapRow->add(std::move(chinese), 1.f);

    auto limited = column(6.f);
    limited->add(caption("maxLines(2)"));
    {
        auto paragraph = std::make_unique<Label>(
            "A capped block shows two lines and then an ellipsis, so a list of cards keeps the same height."
        );
        paragraph->wrap(true);
        paragraph->maxWidth(250.f);
        paragraph->maxLines(2);
        limited->add(std::move(paragraph));
    }

    auto tail   = row(10.f);
    auto elided = column(6.f);
    elided->add(caption("elide: one line, cut with an ellipsis"));
    {
        auto line = std::make_unique<Label>("A single line that is far too long for the column it sits in.");
        line->maxWidth(150.f);
        elided->add(std::move(line));
    }
    {
        auto line = std::make_unique<Label>("The same line when elide is off");
        line->maxWidth(150.f);
        line->elide(false);
        line->wrap(true);
        elided->add(std::move(line));
    }

    auto spaced = column(6.f);
    spaced->add(caption("lineSpacing(3): room between wrapped lines"));
    {
        auto paragraph = std::make_unique<Label>(
            "A little extra room between lines, so a paragraph reads as a block instead of a dense wall."
        );
        paragraph->wrap(true);
        paragraph->maxWidth(200.f);
        paragraph->lineSpacing(3.f);
        spaced->add(std::move(paragraph));
    }
    tail->add(std::move(elided), 1.f);
    tail->add(std::move(spaced), 1.f);

    auto boxes     = row(8.f);
    auto addValign = [&boxes](char const* text, VAlign value) {
        auto box = std::make_unique<Stack>(Stack::Direction::Vertical);
        box->style({.backgroundColor = Rgba::fromRgb(0x1A1D24), .padding = Padding::all(4.f), .borderRadius = 4.f});
        box->fixedSize(150.f, 46.f);
        auto label = std::make_unique<Label>(text, 0.9f);
        label->verticalAlign(value);
        box->add(std::move(label));
        boxes->add(std::move(box));
    };
    addValign("top", VAlign::Top);
    addValign("center", VAlign::Center);
    addValign("bottom", VAlign::Bottom);

    auto body = column(8.f);
    body->add(std::move(grid));
    body->add(std::move(colorBlock));
    body->add(std::move(wrapRow));
    body->add(std::move(limited));
    body->add(std::move(tail));
    body->add(caption("verticalAlign: the text block inside a taller box"));
    body->add(std::move(boxes));
    return page("Label", "A text block: size, align, wrap, elide and line spacing.", std::move(body), back);
}
// ------------------------------------------------------------------- widget page

[[nodiscard]] std::unique_ptr<Widget> widgetPage(std::function<void()> back) {
    auto body = column(8.f);

    body->add(caption("onClick: the label toggles its own text"));
    {
        auto  toggled = std::make_shared<bool>(false);
        auto  label   = std::make_unique<Label>("Click me");
        auto* raw     = label.get();
        label->onClick([raw, toggled] {
            *toggled = !*toggled;
            raw->text(*toggled ? "Clicked!" : "Click me");
            log().debug("demo: base onClick fired, now '{}'", raw->text());
        });
        body->add(std::move(label));
    }

    body->add(caption("onFocus / onBlur: focus the input"));
    {
        auto input = std::make_unique<Input>();
        input->placeholder("Focus me");
        input->onFocus([] { log().debug("demo: input focused"); });
        input->onBlur([] { log().debug("demo: input blurred"); });
        body->add(std::move(input));
    }

    body->add(caption("fixedSize: the input does not fill the row"));
    {
        auto input = std::make_unique<Input>();
        input->placeholder("Narrow input");
        input->fixedSize(160.f, 19.f);
        body->add(std::move(input));
    }

    return page("Widget", "The base class: size constraints and events.", std::move(body), back);
}
// ------------------------------------------------------------------- switch page

[[nodiscard]] std::unique_ptr<Switch> makeSwitch(std::string text, bool checked = false) {
    auto switchWidget = std::make_unique<Switch>();
    switchWidget->text(std::move(text));
    switchWidget->checked(checked);
    return switchWidget;
}

[[nodiscard]] std::unique_ptr<Widget> switchPage(std::function<void()> back) {
    auto left = column(8.f);
    {
        auto basic = makeSwitch("Wi-Fi");
        basic->onCheckedChange([](bool value) { log().debug("demo: wifi={}", value); });
        left->add(std::move(basic));
        left->add(makeSwitch("Bluetooth", true));
        auto disabled = row(8.f);
        auto off      = makeSwitch("Off");
        off->disabled(true);
        auto on = makeSwitch("On", true);
        on->disabled(true);
        disabled->add(std::move(off));
        disabled->add(std::move(on));
        left->add(std::move(disabled));
    }

    auto right = column(8.f);
    {
        auto field = std::make_unique<Field>();
        field->label("Notifications");
        field->invalid(true);
        field->control(makeSwitch("Email me"));
        field->description("Field invalid is red.");
        right->add(std::move(field));
    }
    {
        auto field = std::make_unique<Field>();
        field->label("Airplane mode");
        field->required(true);
        field->control(makeSwitch("On"));
        right->add(std::move(field));
    }

    auto grid = row(10.f);
    grid->add(std::move(left), 1.f);
    grid->add(std::move(right), 1.f);

    auto body = column(8.f);
    body->add(std::move(grid));
    return page("Switch", "A track with a thumb; the colour shows the state.", std::move(body), back);
}
// --------------------------------------------------------------------- spec page

[[nodiscard]] std::unique_ptr<Widget> specPage(std::function<void()> back) {
    auto tree = bul::spec::build([](bul::spec::Builder& ui) {
        ui.label("This page is a builder tree.", 1.05f, true)
            .field(
                "Name",
                [&] { ui.input("Ada Lovelace"); },
                "Field + Input, built by the builder."
            )
            .toggle("Notifications", true)
            .checkbox("Accept terms")
            .add(std::make_unique<Divider>())
            .button("Built by a builder", [] { log().debug("demo: spec button pressed"); })
            .button(
                "Button with styles",
                [] {},
                [](bul::Button& btn) { btn.style({.backgroundColor = Rgba(0x007700)}); }
            );
    });

    auto body = column(8.f);
    body->add(std::move(tree));
    return page("Spec", "A tree from one builder body, not make_unique chains.", std::move(body), back);
}
// --------------------------------------------------------------------- grid page

[[nodiscard]] std::unique_ptr<Widget> gridPage(std::function<void()> back) {
    auto body = column(8.f);
    body->add(caption("Grid: equal cells, row-major, three columns."));

    {
        auto grid = std::make_unique<Grid>(3);
        grid->gap(6.f);
        for (int i = 1; i <= 6; ++i) {
            auto button = std::make_unique<Button>("Cell " + std::to_string(i));
            button->type(Button::Type::Outline);
            grid->add(std::move(button));
        }
        body->add(std::move(grid));
    }

    body->add(caption("Two columns: the cells split the width evenly."));
    {
        auto grid = std::make_unique<Grid>(2);
        grid->gap(6.f);
        grid->add(std::make_unique<Label>("Left column"));
        grid->add(std::make_unique<Label>("Right column"));
        grid->add(std::make_unique<Badge>("A badge"));
        auto toggle = std::make_unique<Switch>();
        toggle->text("A switch");
        grid->add(std::move(toggle));
        body->add(std::move(grid));
    }
    body->add(caption("The same container described by a spec tree."));
    body->add(
        bul::spec::build(
            bul::spec::Grid{
                .columns  = 2,
                .gap      = 6.f,
                .children = {
                             bul::spec::node(bul::spec::Label{.text = "Spec cell"}),
                             bul::spec::node(bul::spec::Button{.text = "Spec button"}),
                             },
    }
        )
    );
    return page("Grid", "Equal cells, row-major, solved by layout::grid.", std::move(body), back);
}

// -------------------------------------------------------------------- table page

[[nodiscard]] std::unique_ptr<Widget> tablePage(std::function<void()> back) {
    auto body = column(8.f);
    body->add(caption("Table: a fixed name column, a flexible value column."));

    {
        auto table = std::make_unique<Table>();
        table->column({.value = 90.f});
        table->column({.weight = 1.f});
        // Every row is a weight: the rows stay the same height instead of the
        // fixed header row being shorter than the data rows.
        table->row({.weight = 1.f});
        table->row({.weight = 1.f});
        table->row({.weight = 1.f});
        table->cell(0, 0, std::make_unique<Label>("Name", 0.9f));
        table->cell(0, 1, std::make_unique<Label>("Value", 0.9f));
        table->cell(1, 0, std::make_unique<Label>("Gold"));
        table->cell(1, 1, std::make_unique<Label>("12"));
        table->cell(2, 0, std::make_unique<Label>("Level"));
        table->cell(2, 1, std::make_unique<Label>("42"));
        body->add(std::move(table));
    }

    body->add(caption("A spec tree: tracks and cells as data (no border)."));
    body->add(
        bul::spec::build(
            bul::spec::Table{
                // The same tracks as the table above, so the columns line up.
                .columns = {{.value = 90.f}, {.weight = 1.f}},
                .rows    = {{.weight = 1.f}},
                .border  = false,
                .cells   = {
                            {.row = 0, .column = 0, .control = bul::spec::node(bul::spec::Label{.text = "Spec"})},
                            {.row = 0, .column = 1, .control = bul::spec::node(bul::spec::Label{.text = "table"})},
                            },
    }
        )
    );
    return page("Table", "Cells on fixed and flexible tracks, solved by layout::table.", std::move(body), back);
}
// -------------------------------------------------------------------- style page

/// Theme presets: setTheme repaints the whole window with the new palette, so a
/// switch is visible on every page (and only when the user asks for it).
[[nodiscard]] Theme themeOcean() {
    Theme theme       = Theme::neutral();
    theme.panel       = Rgba::fromRgb(0x0E1A2B);
    theme.panelBorder = Rgba::fromRgb(0x22405F);
    theme.accent      = Rgba::fromRgb(0x4CC2FF);
    theme.button      = Rgba::fromRgb(0x1B2C42);
    theme.buttonHover = Rgba::fromRgb(0x27405C);
    theme.input       = Rgba::fromRgb(0x0A1422);
    theme.inputBorder = Rgba::fromRgb(0x22405F);
    return theme;
}

[[nodiscard]] Theme themeSunset() {
    Theme theme       = Theme::neutral();
    theme.panel       = Rgba::fromRgb(0x2A1B16);
    theme.panelBorder = Rgba::fromRgb(0x53342A);
    theme.accent      = Rgba::fromRgb(0xFF9A4C);
    theme.button      = Rgba::fromRgb(0x3B2620);
    theme.buttonHover = Rgba::fromRgb(0x54402F);
    theme.input       = Rgba::fromRgb(0x1F1410);
    theme.inputBorder = Rgba::fromRgb(0x53342A);
    return theme;
}

// --------------------------------------------------------------------- style page

void installStyleRules() {
    using namespace bul::literals;

    StyleSheet sheet;
    sheet.className("card").set({
        .backgroundColor = Rgba::fromRgb(0x161B24),
        .borderColor     = Rgba::fromRgb(0x2E3A4C),
        .borderWidth     = 1.f,
        .padding         = Padding::all(8.f),
        .borderRadius    = 10.f,
    });

    sheet.type("Label").className("big").set({.fontSize = 1.6_em});
    sheet.type("Label").className("spaced").set({.letterSpacing = 2.f});
    sheet.type("Label").className("emph").set({.color = Rgba::fromRgb(0xFFD479), .fontWeight = FontWeight::Bold});
    sheet.type("Label").className("quote").set({.fontStyle = FontStyle::Italic});
    sheet.type("Label").className("glitch").set({.obfuscated = true});
    sheet.type("Label").className("upper").set({.textTransform = TextTransform::Uppercase});
    sheet.type("Label").className("center").set({.textAlign = Align::Center});
    sheet.type("Label").className("dim").set({.opacity = 0.5f});
    sheet.type("Label").className("hidden").set({.visibility = Visibility::Hidden});
    sheet.type("Label").className("gone").set({.display = Display::None});

    // Descendant + structural pseudo class.
    sheet.type("Stack").className("rows").type("Label").pseudo("first-child").set({.color = Rgba::fromRgb(0x59A9FF)});

    // Attribute selector.
    sheet.type("Badge")
        .attr("badge", "beta")
        .set({
            .color           = Rgba::fromRgb(0x8CC4FF),
            .backgroundColor = Rgba::fromRgb(0x23324A),
            .padding         = Padding::all(3.f),
            .borderRadius    = 4.f,
        });

    // Components: surface, hover state, field padding and rounded corners.
    sheet.type("Button").className("danger").set({
        .backgroundColor = Rgba::fromRgb(0xE5484D),
        .borderRadius    = 8.f,
    });
    sheet.type("Button").className("danger").pseudo("hover").set({.backgroundColor = Rgba::fromRgb(0xC93C41)});
    sheet.type("Input").className("field").set({.padding = Padding::symmetric(10.f, 6.f)});

    setStyleSheet(std::move(sheet));
}

void clearStyleRules() { setStyleSheet({}); }

[[nodiscard]] std::unique_ptr<Widget> stylePage(std::function<void()> back) {
    auto body = column(8.f);

    body->add(caption("theme: switching repaints the whole window"));
    {
        auto presets = row(6.f);
        presets->add(std::make_unique<Button>("Neutral", [] { setTheme(Theme::neutral()); }));
        presets->add(std::make_unique<Button>("Ocean", [] { setTheme(themeOcean()); }));
        presets->add(std::make_unique<Button>("Sunset", [] { setTheme(themeSunset()); }));
        body->add(std::move(presets));
    }

    body->add(caption("inline style on a container colours its whole subtree"));
    {
        auto group = column(6.f);
        group->style({.color = Rgba::fromRgb(0x8CC4FF), .accentColor = Rgba::fromRgb(0xFFB454)});
        group->add(std::make_unique<Label>("Inherited text colour"));
        auto child = std::make_unique<Label>("A child may override it");
        child->style({.color = Rgba::fromRgb(0x46A758)});
        group->add(std::move(child));
        auto box = std::make_unique<Checkbox>();
        box->text("Accent comes from the container");
        box->checked(true);
        group->add(std::move(box));
        auto styledButton = std::make_unique<Button>("Styled button");
        styledButton->style({.color = Rgba::fromRgb(0x0E1116), .backgroundColor = Rgba::fromRgb(0x46A758)});
        group->add(std::move(styledButton));
        body->add(std::move(group));
    }

    body->add(caption("stylesheet: type / class / id / attribute / pseudo selectors"));
    {
        auto commands = row(6.f);
        commands->add(std::make_unique<Button>("Apply rules", [] { installStyleRules(); }));
        commands->add(std::make_unique<Button>("Clear rules", [] { clearStyleRules(); }));
        body->add(std::move(commands));
    }

    body->add(caption("box: background, border, padding and border-radius on class \"card\""));
    {
        auto card = column(4.f);
        card->className("card");
        card->add(std::make_unique<Label>("className = \"card\""));
        card->add(caption("background, 1 unit border, 8 padding, radius 10"));
        body->add(std::move(card));
    }

    body->add(caption("text: size, spacing, weight, style, transform, obfuscated"));
    {
        auto lines = column(3.f);
        auto add   = [&lines](char const* text, char const* className) {
            auto label = std::make_unique<Label>(text);
            label->className(className);
            lines->add(std::move(label));
        };
        add("big: font-size 1.6em", "big");
        add("spaced: letter-spacing 2", "spaced");
        add("emph: bold and a colour", "emph");
        add("quote: italic", "quote");
        add("glitch: obfuscated random glyphs", "glitch");
        add("upper: text-transform uppercase", "upper");
        add("centered: text-align center", "center");
        add("dim: opacity 0.5", "dim");
        add("hidden: visibility hidden, space kept", "hidden");
        add("gone: display none, no space at all", "gone");
        body->add(std::move(lines));
    }

    body->add(caption("structural: .rows Label:first-child"));
    {
        auto rows = column(3.f);
        rows->className("rows");
        rows->add(std::make_unique<Label>("the first child takes the accent colour"));
        rows->add(std::make_unique<Label>("the second child keeps the default"));
        body->add(std::move(rows));
    }

    body->add(caption("attribute: Badge[badge=beta]"));
    {
        auto badges = row(6.f);
        auto beta   = std::make_unique<Badge>("beta", Badge::Variant::Secondary);
        beta->attr("badge", "beta");
        badges->add(std::move(beta));
        badges->add(std::make_unique<Badge>("plain", Badge::Variant::Secondary));
        body->add(std::move(badges));
    }

    body->add(caption("components: .danger surface, :hover colour, rounded corners, field padding"));
    {
        auto components = row(6.f);
        auto danger     = std::make_unique<Button>("danger", [] {});
        danger->className("danger");
        components->add(std::move(danger));
        auto again = std::make_unique<Button>("hover me", [] {});
        again->className("danger");
        components->add(std::move(again));
        body->add(std::move(components));
    }
    {
        auto input = std::make_unique<Input>();
        input->placeholder("Input.field: padding from the sheet");
        input->className("field");
        body->add(std::move(input));
    }

    return page("Style", "Inline style over the theme, and a stylesheet with selectors.", std::move(body), back);
}

// ------------------------------------------------------------------- scroll page

[[nodiscard]] std::unique_ptr<Widget> scrollPage(std::function<void()> back) {
    auto body = column(8.f);
    body->add(caption("ScrollView: the content is taller than its viewport."));

    auto view = std::make_unique<ScrollView>();
    view->viewport(110.f);
    {
        // Interactive children: the list holds buttons, so the viewport has to
        // clip their surfaces and their text alike.
        auto list = column(4.f);
        for (int i = 1; i <= 20; ++i) {
            list->add(std::make_unique<Button>("Row " + std::to_string(i), [] {}));
        }
        view->content(std::move(list));
    }
    ScrollView* raw = view.get();
    body->add(std::move(view));

    auto controls = row(6.f);
    controls->add(std::make_unique<Button>("Up", [raw] { raw->scrollBy(-24.f); }));
    controls->add(std::make_unique<Button>("Down", [raw] { raw->scrollBy(24.f); }));
    controls->add(std::make_unique<Button>("Top", [raw] { raw->scrollTo(0.f); }));
    body->add(std::move(controls));

    body->add(caption("The wheel scrolls it; the buttons scroll programmatically."));

    body->add(caption("Horizontal: a wide row gets a bar on the bottom automatically."));
    {
        auto wide = std::make_unique<ScrollView>();
        wide->fixedWidth(220.f);
        auto list = row(6.f);
        for (int i = 1; i <= 8; ++i) {
            list->add(std::make_unique<Button>("Item " + std::to_string(i), [] {}));
        }
        wide->content(std::move(list));
        ScrollView* hraw = wide.get();
        body->add(std::move(wide));

        auto horizontal = row(6.f);
        horizontal->add(std::make_unique<Button>("Left", [hraw] { hraw->scrollByX(-24.f); }));
        horizontal->add(std::make_unique<Button>("Right", [hraw] { hraw->scrollByX(24.f); }));
        body->add(std::move(horizontal));
        body->add(caption("Shift+wheel, dragging the bottom bar, or the buttons scroll it sideways."));
    }

    return page("Scroll", "A viewport over a taller list, with a scrollbar.", std::move(body), back);
}
// -------------------------------------------------------------------- badge page

/// A pill-shaped badge rule, to show the style layer reaches a decoration too.
void installBadgeRule() {
    StyleSheet sheet;
    sheet.type("Badge").className("pill").set({
        .color           = Rgba::fromRgb(0x8CC4FF),
        .backgroundColor = Rgba::fromRgb(0x23324A),
        .borderColor     = Rgba::fromRgb(0x8CC4FF),
        .padding         = Padding::symmetric(10.f, 2.f),
        .borderRadius    = 9.f,
        .letterSpacing   = 0.5f,
    });
    setStyleSheet(std::move(sheet));
}

[[nodiscard]] std::unique_ptr<Widget> badgePage(std::function<void()> back) {
    auto body = column(8.f);

    body->add(caption("variants: one shape, four surfaces"));
    {
        auto badges = row(6.f);
        badges->add(std::make_unique<Badge>("New"));
        badges->add(std::make_unique<Badge>("Beta", Badge::Variant::Secondary));
        badges->add(std::make_unique<Badge>("Docs", Badge::Variant::Outline));
        badges->add(std::make_unique<Badge>("Broken", Badge::Variant::Destructive));
        body->add(std::move(badges));
    }

    body->add(caption("next to a label: a FieldLabel takes any badge widget"));
    {
        auto label = std::make_unique<FieldLabel>("Workspace");
        label->badge(std::make_unique<Badge>("Recommended", Badge::Variant::Secondary));
        body->add(std::move(label));
    }

    body->add(caption("the style layer paints them too: padding, radius, colours"));
    {
        auto commands = row(6.f);
        commands->add(std::make_unique<Button>("Apply badge rule", [] { installBadgeRule(); }));
        commands->add(std::make_unique<Button>("Clear rules", [] { clearStyleRules(); }));
        body->add(std::move(commands));
    }
    {
        auto badges = row(6.f);
        auto first  = std::make_unique<Badge>("tag", Badge::Variant::Secondary);
        first->className("pill");
        badges->add(std::move(first));
        auto second = std::make_unique<Badge>("rounded", Badge::Variant::Outline);
        second->className("pill");
        badges->add(std::move(second));
        body->add(std::move(badges));
    }

    body->add(caption("decoration only: not focusable, and never swallows a click."));
    return page("Badge", "A small annotation next to content.", std::move(body), back);
}

// -------------------------------------------------------------------- field page

[[nodiscard]] std::unique_ptr<Widget> fieldPage(std::function<void()> back) {
    auto body = column(8.f);

    body->add(caption("vertical (the default): label, control, description"));
    {
        auto field = std::make_unique<Field>();
        field->label("Email");
        auto input = std::make_unique<Input>();
        input->placeholder("you@example.com");
        field->control(std::move(input));
        field->description("Only used for receipts.");
        body->add(std::move(field));
    }

    body->add(caption("horizontal: the label moves to the left, the control takes the rest"));
    {
        auto field = std::make_unique<Field>();
        field->orientation(Field::Orientation::Horizontal);
        field->label("Search");
        auto input = std::make_unique<Input>();
        input->placeholder("Find a component");
        field->control(std::move(input));
        body->add(std::move(field));
    }

    body->add(caption("a field label can carry a badge"));
    {
        auto field = std::make_unique<Field>();
        auto label = std::make_unique<FieldLabel>("Plan");
        label->badge(std::make_unique<Badge>("Beta", Badge::Variant::Secondary));
        field->label(std::move(label));
        field->control(std::make_unique<Select>()); // see the Select page for items
        body->add(std::move(field));
    }

    body->add(caption("required: the label gets the marker, the control knows too"));
    {
        auto field = std::make_unique<Field>();
        field->required(true);
        field->label("Display name");
        auto input = std::make_unique<Input>();
        input->placeholder("Ada Lovelace");
        field->control(std::move(input));
        body->add(std::move(field));
    }

    body->add(caption("invalid: the control turns red, the marker stays"));
    {
        auto field = std::make_unique<Field>();
        field->invalid(true);
        field->label("Email");
        auto input = std::make_unique<Input>();
        input->value("not-an-email");
        field->control(std::move(input));
        field->description("The address is missing the domain.");
        body->add(std::move(field));
    }

    body->add(caption("disabled: every part dims and the control stops taking input"));
    {
        auto field = std::make_unique<Field>();
        field->disabled(true);
        field->label("Seat");
        auto input = std::make_unique<Input>();
        input->value("12A");
        field->control(std::move(input));
        body->add(std::move(field));
    }

    body->add(caption("the control is a slot: the same field can hold a checkbox"));
    {
        auto field = std::make_unique<Field>();
        field->gap(4.f);
        field->label("Notifications");
        auto box = std::make_unique<Checkbox>();
        box->text("Email me about releases");
        box->checked(true);
        field->control(std::move(box));
        body->add(std::move(field));
    }

    return page("Field", "Label, control and description, with the state carried down.", std::move(body), back);
}

// -------------------------------------------------------------------- slider page

[[nodiscard]] std::unique_ptr<Widget> sliderPage(std::function<void()> back) {
    auto body = column(8.f);

    body->add(caption("the options slider: a rounded track, the label centred, the handle on top"));
    {
        auto slider = std::make_unique<Slider>();
        slider->text("Mic Volume: 100%");
        // The slider keeps the label literal; the page updates it itself.
        auto* raw = slider.get();
        slider->onValueChange([raw](float value) {
            raw->text("Mic Volume: " + raw->valueText() + "%");
            log().debug("demo: mic volume={}", value);
        });
        slider->value(100.f);
        body->add(std::move(slider));
    }

    body->add(caption("range and step: 0 to 1 in tenths, or continuous"));
    {
        auto slider = std::make_unique<Slider>();
        slider->text("Opacity: 0.5");
        slider->maximum(1.f);
        slider->step(0.1f);
        slider->value(0.5f);
        body->add(std::move(slider));
    }
    {
        auto slider = std::make_unique<Slider>();
        slider->text("Continuous");
        slider->maximum(1.f);
        slider->step(0.f);
        slider->value(0.3f);
        body->add(std::move(slider));
    }

    body->add(caption("readOnly and disabled"));
    {
        auto states   = row(8.f);
        auto readOnly = std::make_unique<Slider>();
        readOnly->text("Read only: 40%");
        readOnly->value(40.f);
        readOnly->readOnly(true);
        states->add(std::move(readOnly), 1.f);
        auto disabled = std::make_unique<Slider>();
        disabled->text("Disabled: 60%");
        disabled->value(60.f);
        disabled->disabled(true);
        states->add(std::move(disabled), 1.f);
        body->add(std::move(states));
    }

    body->add(caption("invalid: a red edge and a red cast over the track"));
    {
        auto slider = std::make_unique<Slider>();
        slider->text("Too loud: 90%");
        slider->value(90.f);
        slider->invalid(true);
        body->add(std::move(slider));
    }

    body->add(caption("inside a field: label, slider, description"));
    {
        auto field = std::make_unique<Field>();
        field->label("Music Volume");
        auto slider = std::make_unique<Slider>();
        slider->text("70%");
        slider->value(70.f);
        field->control(std::move(slider));
        field->description("The field carries disabled, invalid and required down to the slider.");
        body->add(std::move(field));
    }

    return page(
        "Slider",
        "Pick a number in a range; the label is plain text, the handle shows the value.",
        std::move(body),
        back
    );
}

// -------------------------------------------------------------------- image page

/// Writes a 16 x 16 checkerboard png into the temp folder, so the Image page can
/// show that a local file loads the same way as a game texture.
std::string ensureLocalDemoImage() {
    static unsigned char const kPng[] = {
        0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44, 0x52, 0x00,
        0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x10, 0x08, 0x06, 0x00, 0x00, 0x00, 0x1F, 0xF3, 0xFF, 0x61, 0x00,
        0x00, 0x00, 0x01, 0x73, 0x52, 0x47, 0x42, 0x00, 0xAE, 0xCE, 0x1C, 0xE9, 0x00, 0x00, 0x00, 0x04, 0x67,
        0x41, 0x4D, 0x41, 0x00, 0x00, 0xB1, 0x8F, 0x0B, 0xFC, 0x61, 0x05, 0x00, 0x00, 0x00, 0x09, 0x70, 0x48,
        0x59, 0x73, 0x00, 0x00, 0x0E, 0xC3, 0x00, 0x00, 0x0E, 0xC3, 0x01, 0xC7, 0x6F, 0xA8, 0x64, 0x00, 0x00,
        0x00, 0x39, 0x49, 0x44, 0x41, 0x54, 0x38, 0x4F, 0x63, 0x88, 0x5C, 0xF9, 0xFF, 0x3F, 0x32, 0x96, 0xD3,
        0xB0, 0x40, 0xC1, 0x84, 0xE4, 0x19, 0x08, 0x29, 0x20, 0x24, 0x3F, 0x08, 0x0C, 0x40, 0x17, 0x20, 0xA4,
        0x01, 0x5D, 0x7E, 0x38, 0x18, 0x80, 0x2E, 0x40, 0x48, 0x03, 0xBA, 0xFC, 0x70, 0x30, 0x00, 0x5D, 0x80,
        0x90, 0x06, 0x74, 0xF9, 0x61, 0x60, 0x00, 0x00, 0xFD, 0x93, 0x3E, 0x9F, 0x84, 0xCC, 0x30, 0x22, 0x00,
        0x00, 0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82,
    };
    std::string const path = (std::filesystem::temp_directory_path() / "bedrockuilib_demo.png").string();
    std::ofstream     out{path, std::ios::binary};
    out.write(reinterpret_cast<char const*>(kPng), static_cast<std::streamsize>(sizeof(kPng)));
    return path;
}

[[nodiscard]] std::unique_ptr<Widget> imagePage(std::function<void()> back) {
    auto body = column(8.f);

    body->add(caption("a texture from the game's resources, at its natural size"));
    {
        auto icons = row(8.f);
        icons->add(std::make_unique<Image>("textures/ui/heart"));
        icons->add(std::make_unique<Image>("textures/ui/heart_half"));
        icons->add(std::make_unique<Image>("textures/ui/heart_background"));
        icons->add(std::make_unique<Image>("textures/ui/armor_full"));
        icons->add(std::make_unique<Image>("textures/ui/armor_half"));
        icons->add(std::make_unique<Image>("textures/ui/armor_empty"));
        body->add(std::move(icons));
    }

    body->add(caption("fit modes in a 64 x 24 box: contain, cover, stretch"));
    {
        auto fits    = row(8.f);
        auto contain = std::make_unique<Image>("textures/ui/heart");
        contain->fixedSize(64.f, 24.f);
        contain->fit(Image::Fit::Contain);
        fits->add(std::move(contain));
        auto cover = std::make_unique<Image>("textures/ui/heart");
        cover->fixedSize(64.f, 24.f);
        cover->fit(Image::Fit::Cover);
        fits->add(std::move(cover));
        auto stretch = std::make_unique<Image>("textures/ui/heart");
        stretch->fixedSize(64.f, 24.f);
        stretch->fit(Image::Fit::Stretch);
        fits->add(std::move(stretch));
        body->add(std::move(fits));
    }

    body->add(caption("fixedSize scales the picture; tint multiplies its colours"));
    {
        auto scaled = row(8.f);
        auto big    = std::make_unique<Image>("textures/ui/heart");
        big->fixedSize(48.f, 48.f);
        big->fit(Image::Fit::Stretch);
        scaled->add(std::move(big));
        auto tinted = std::make_unique<Image>("textures/ui/heart");
        tinted->fixedSize(48.f, 48.f);
        tinted->fit(Image::Fit::Stretch);
        tinted->tint(Rgba::fromRgb(0x59A9FF));
        scaled->add(std::move(tinted));
        auto missing = std::make_unique<Image>("textures/ui/not_a_texture");
        missing->fixedSize(48.f, 48.f);
        scaled->add(std::move(missing));
        body->add(std::move(scaled));
    }

    body->add(caption("a local file: a png written to the temp folder, loaded by path"));
    {
        auto local = std::make_unique<Image>(ensureLocalDemoImage());
        local->fixedSize(64.f, 64.f);
        local->fit(Image::Fit::Contain);
        body->add(std::move(local));
    }

    return page("Image", "A picture from the game's resources or a local image file.", std::move(body), back);
}

// -------------------------------------------------------------------- custom page

[[nodiscard]] std::unique_ptr<Widget> customPage(std::function<void()> back) {
    auto body = column(8.f);

    body->add(caption("a class that inherits Widget and overrides typeName, measureContent and paintContent"));
    {
        auto first = std::make_unique<Gauge>(0.25f);
        body->add(std::move(first));
        auto second = std::make_unique<Gauge>(0.75f);
        body->add(std::move(second));
    }

    body->add(caption("registered with registerWidget<Gauge>(\"Gauge\"), so createWidget builds it by name"));
    {
        auto created = createWidget("Gauge");
        if (auto* gauge = dynamic_cast<Gauge*>(created.get())) {
            gauge->value(0.9f);
            body->add(std::move(created));
        }
    }

    body->add(caption("the spec tree reaches the same registered type: ui.custom(\"Gauge\", ...)"));
    {
        spec::Builder ui;
        ui.custom("Gauge", [](Widget& widget) {
            if (auto* gauge = dynamic_cast<Gauge*>(&widget)) {
                gauge->value(0.6f);
            }
        });
        body->add(ui.build());
    }

    body->add(caption("a stylesheet selects it by its type name: Gauge { accent-color: ... }"));
    {
        auto commands = row(6.f);
        commands->add(std::make_unique<Button>("Apply Gauge rule", [] {
            StyleSheet sheet;
            sheet.type("Gauge").set({.accentColor = Rgba::fromRgb(0x7CFC00)});
            setStyleSheet(std::move(sheet));
        }));
        commands->add(std::make_unique<Button>("Clear rules", [] { clearStyleRules(); }));
        body->add(std::move(commands));
    }

    body->add(caption("a subclass of a built-in control: inherits Button and adds a stripe"));
    {
        auto buttons = row(6.f);
        buttons->add(std::make_unique<AccentButton>("Inherited Button", [] {}));
        body->add(std::move(buttons));
    }

    return page(
        "Custom",
        "Inherit Widget to write a control; register it to create it by name.",
        std::move(body),
        back
    );
}

// --------------------------------------------------------------------- tabs page

[[nodiscard]] std::unique_ptr<Widget> tabsPage(std::function<void()> back) {
    auto body = column(8.f);

    auto status = std::make_unique<Label>("last event: (none)");
    status->muted();
    Label* const statusLabel = status.get();

    auto paneText = [](std::string text) { return std::make_unique<Label>(std::move(text), 0.9f); };

    body->add(caption("plain, top: click a tab or use the arrow keys while the strip has focus"));
    {
        auto tabs = std::make_unique<Tabs>();
        tabs->pane("user", "User", paneText("User settings and profile."));
        tabs->pane("config", "Config", paneText("General configuration."));
        tabs->pane("role", "Role", paneText("Roles and permissions."));
        tabs->pane("task", "Task", paneText("Background tasks."));
        tabs->onTabClick([statusLabel](std::string const& name) { statusLabel->text("tab-click: " + name); });
        tabs->onTabChange([statusLabel](std::string const& name) { statusLabel->text("tab-change: " + name); });
        body->add(std::move(tabs));
    }

    body->add(caption("card, editable: add with +, close with x"));
    {
        auto tabs = std::make_unique<Tabs>();
        tabs->type(Tabs::Type::Card);
        tabs->editable(true);
        tabs->pane("tab1", "Tab 1", paneText("First tab content."));
        tabs->pane("tab2", "Tab 2", paneText("Second tab content."));
        tabs->onTabAdd([statusLabel](std::string const& name) { statusLabel->text("tab-add: " + name); });
        tabs->onTabRemove([statusLabel](std::string const& name) { statusLabel->text("tab-remove: " + name); });
        tabs->onEdit([statusLabel](std::string const& name, Tabs::Edit edit) {
            statusLabel->text(std::string{edit == Tabs::Edit::Add ? "edit(add): " : "edit(remove): "} + name);
        });
        body->add(std::move(tabs));
    }

    body->add(caption("vertical tabs on the left; one tab is disabled"));
    {
        auto tabs = std::make_unique<Tabs>();
        tabs->tabPosition(Tabs::Position::Left);
        tabs->pane("user", "User", paneText("The left strip stacks tabs and marks the active one with a bar."));
        tabs->pane("config", "Config", paneText("Disabled tabs ignore clicks and arrow keys skip them."), true);
        tabs->pane("role", "Role", paneText("Third pane."));
        tabs->pane("task", "Task", paneText("Fourth pane."));
        body->add(std::move(tabs));
    }

    body->add(caption("stretched card tabs on the bottom, and a border-card"));
    {
        auto stretched = std::make_unique<Tabs>();
        stretched->type(Tabs::Type::Card);
        stretched->tabPosition(Tabs::Position::Bottom);
        stretched->stretch(true);
        stretched->pane("left", "Left", paneText("Stretched to half of the header each."));
        stretched->pane("right", "Right", paneText("Second stretched tab."));
        body->add(std::move(stretched));

        auto border = std::make_unique<Tabs>();
        border->type(Tabs::Type::BorderCard);
        border->pane("overview", "Overview", paneText("Border-card style: a framed bar above the pane."));
        border->pane("details", "Details", paneText("Second border-card pane."));
        body->add(std::move(border));
    }

    body->add(std::move(status));
    return page("Tabs", "Tabbed panes: plain, card and border-card, on any side.", std::move(body), back);
}

// ----------------------------------------------------------------- collapse page

[[nodiscard]] std::unique_ptr<Widget> collapsePage(std::function<void()> back) {
    auto body = column(8.f);

    auto status = std::make_unique<Label>("last event: (none)");
    status->muted();
    Label* const statusLabel = status.get();

    auto namesText = [](std::vector<std::string> const& names) {
        if (names.empty()) {
            return std::string{"[]"};
        }
        std::string text = "[";
        for (std::size_t i = 0; i < names.size(); ++i) {
            if (i > 0) {
                text += ", ";
            }
            text += names[i];
        }
        text += "]";
        return text;
    };
    auto onCollapseChange = [statusLabel, namesText](std::vector<std::string> const& names) {
        statusLabel->text("change: " + namesText(names));
    };
    auto bodyLabel = [](std::string text) {
        auto label = std::make_unique<Label>(std::move(text), 0.9f);
        label->wrap(true);
        return label;
    };

    body->add(caption("basic: click a header to expand or collapse its panel"));
    {
        auto collapse = std::make_unique<Collapse>();
        collapse->item(
            "consistency",
            "Consistency",
            bodyLabel("Consistent with real life and consistent within the interface: the same style, icons and wording in every place.")
        );
        collapse->item(
            "feedback",
            "Feedback",
            bodyLabel("Operation feedback and visual feedback: show the result of every action through style updates and interactive effects.")
        );
        collapse->item("efficiency", "Efficiency", bodyLabel("Efficiency: keep the steps short and the layout clear."));
        collapse->item("controllability", "Controllability", bodyLabel("Controllability: the user stays in charge of every change."));
        collapse->onChange(onCollapseChange);
        body->add(std::move(collapse));
    }

    body->add(caption("accordion: only one panel is open at a time"));
    {
        auto collapse = std::make_unique<Collapse>();
        collapse->accordion(true);
        collapse->activeNames({"accordion-1"});
        collapse->item("accordion-1", "Expanded by default", bodyLabel("The active names were set before layout."));
        collapse->item("accordion-2", "Second panel", bodyLabel("Opening this one closes the first."));
        collapse->item("accordion-3", "Disabled panel", bodyLabel("This panel cannot be opened."), true);
        collapse->onChange(onCollapseChange);
        body->add(std::move(collapse));
    }

    body->add(caption("expand icon on the left, a custom text icon, and a disabled item"));
    {
        auto collapse = std::make_unique<Collapse>();
        collapse->expandIconPosition(Collapse::IconPosition::Left);
        collapse->item("left-1", "Icon on the left", bodyLabel("The chevron sits before the title."));
        collapse->item("left-2", "Custom icon", bodyLabel("An item can replace the chevron with its own icon text."));
        collapse->icon("left-2", "+");
        collapse->item("left-3", "Disabled", bodyLabel("Disabled items ignore clicks and keyboard navigation."), true);
        body->add(std::move(collapse));
    }

    body->add(std::move(status));
    return page(
        "Collapse",
        "Collapsible panels: basic, accordion, and the expand icon on the left.",
        std::move(body),
        back
    );
}

// ------------------------------------------------------------------- tooltip page

[[nodiscard]] std::unique_ptr<Widget> tooltipPage(std::function<void()> back) {
    auto body = column(8.f);

    auto wrap = [](std::string                   label,
                   std::string                   tipText,
                   Tooltip::Placement            placement,
                   std::function<void(Tooltip&)> configure = {}) {
        auto tip = std::make_unique<Tooltip>(std::make_unique<Button>(std::move(label), [] {}));
        tip->content(std::move(tipText));
        tip->placement(placement);
        if (configure) {
            configure(*tip);
        }
        return tip;
    };

    body->add(caption("placements: the bubble sits beside the control and the arrow points at it"));
    {
        auto placements = row(8.f);
        placements->add(wrap("Top left", "Top Left tooltip text", Tooltip::Placement::TopStart));
        placements->add(wrap("Top", "Top tooltip text", Tooltip::Placement::Top));
        placements->add(wrap("Top right", "Top Right tooltip text", Tooltip::Placement::TopEnd));
        placements->add(wrap("Bottom left", "Bottom Left tooltip text", Tooltip::Placement::BottomStart));
        body->add(std::move(placements));
    }
    {
        auto placements = row(8.f);
        placements->add(wrap("Bottom", "Bottom tooltip text", Tooltip::Placement::Bottom));
        placements->add(wrap("Bottom right", "Bottom Right tooltip text", Tooltip::Placement::BottomEnd));
        placements->add(wrap("Left", "Left tooltip text", Tooltip::Placement::Left));
        placements->add(wrap("Right", "Right tooltip text", Tooltip::Placement::Right));
        body->add(std::move(placements));
    }
    {
        auto placements = row(8.f);
        placements->add(wrap("Left start", "Left Start tooltip text", Tooltip::Placement::LeftStart));
        placements->add(wrap("Left end", "Left End tooltip text", Tooltip::Placement::LeftEnd));
        placements->add(wrap("Right start", "Right Start tooltip text", Tooltip::Placement::RightStart));
        placements->add(wrap("Right end", "Right End tooltip text", Tooltip::Placement::RightEnd));
        body->add(std::move(placements));
    }

    body->add(caption("effects: dark (default) and light"));
    {
        auto effects = row(8.f);
        effects->add(wrap("Dark", "Dark tooltip", Tooltip::Placement::Top));
        effects->add(wrap("Light", "Light tooltip", Tooltip::Placement::Top, [](Tooltip& tip) {
            tip.effect(Tooltip::Effect::Light);
        }));
        body->add(std::move(effects));
    }

    body->add(caption("delays, arrow and offset"));
    {
        auto options = row(8.f);
        options->add(wrap("openDelay 0.3s", "Shown after 0.3 seconds", Tooltip::Placement::Top, [](Tooltip& tip) {
            tip.openDelay(0.3f);
        }));
        options->add(
            wrap("hideAfter 1.5s", "Hides itself after 1.5 seconds", Tooltip::Placement::Top, [](Tooltip& tip) {
                tip.hideAfter(1.5f);
            })
        );
        options->add(wrap("No arrow", "No arrow on this bubble", Tooltip::Placement::Top, [](Tooltip& tip) {
            tip.showArrow(false);
        }));
        options->add(wrap("Offset 8", "Offset bubble", Tooltip::Placement::Top, [](Tooltip& tip) { tip.offset(8.f); }));
        body->add(std::move(options));
    }

    body->add(caption("manual: hover does nothing; the buttons control visible()"));
    {
        auto manual = std::make_unique<Tooltip>(std::make_unique<Label>("Manual target"));
        manual->content("Shown by the buttons below");
        manual->placement(Tooltip::Placement::Top);
        manual->manual(true);
        Tooltip* raw = manual.get();
        body->add(std::move(manual));

        auto controls = row(8.f);
        controls->add(std::make_unique<Button>("Show tooltip", [raw] { raw->visible(true); }));
        controls->add(std::make_unique<Button>("Hide tooltip", [raw] { raw->hide(); }));
        auto disabled =
            wrap("Disabled", "Never shows", Tooltip::Placement::Top, [](Tooltip& tip) { tip.disabled(true); });
        controls->add(std::move(disabled));
        body->add(std::move(controls));
    }

    body->add(caption("wrapping a control keeps its input: type in the field below"));
    {
        auto input = std::make_unique<Tooltip>(std::make_unique<Input>("type here"));
        input->content("The input still receives clicks and typing through the wrapper");
        input->placement(Tooltip::Placement::Top);
        input->openDelay(0.2f);
        body->add(std::move(input));
    }

    return page("Tooltip", "A text bubble shown beside a control on hover.", std::move(body), back);
}

// ------------------------------------------------------------------- navmenu page

[[nodiscard]] std::unique_ptr<Widget> navMenuPage(std::function<void()> back) {
    auto body = column(8.f);

    auto status = std::make_unique<Label>("last event: (none)");
    status->muted();
    Label* const statusLabel = status.get();

    auto report = [statusLabel](char const* kind, std::string const& index, std::vector<std::string> const& path) {
        std::string trail;
        for (std::size_t i = 0; i < path.size(); ++i) {
            trail += (i == 0 ? "" : " / ") + path[i];
        }
        std::string text = std::string{kind} + ": " + index;
        if (!trail.empty()) {
            text += " [" + trail + "]";
        }
        statusLabel->text(std::move(text));
    };
    auto leaf = [](std::string index, std::string title, bool disabled = false) {
        NavMenuItem item;
        item.index    = std::move(index);
        item.title    = std::move(title);
        item.disabled = disabled;
        return item;
    };

    body->add(caption("horizontal: hover opens a submenu, moving over a nested submenu opens the next popup"));
    {
        auto menu = std::make_unique<NavMenu>();
        menu->mode(NavMenu::Mode::Horizontal);
        menu->trigger(NavMenu::Trigger::Hover);
        menu->active("home");

        NavMenuItem work;
        work.index = "work";
        work.title = "My work";
        NavMenuItem more;
        more.index    = "more";
        more.title    = "More";
        more.children = {leaf("more-1", "Option A"), leaf("more-2", "Option B")};
        work.children = {leaf("work-1", "Option 1"), leaf("work-2", "Option 2"), more};

        menu->item("home", "Processing");
        menu->item(work);
        menu->item("messages", "Messages", {}, true);
        menu->item("orders", "Orders");
        menu->onSelect([report](std::string const& index, std::vector<std::string> const& path) {
            report("select", index, path);
        });
        menu->onOpen([report](std::string const& index, std::vector<std::string> const& path) {
            report("open", index, path);
        });
        menu->onClose([report](std::string const& index, std::vector<std::string> const& path) {
            report("close", index, path);
        });
        body->add(std::move(menu));
    }

    body->add(caption("vertical: submenus expand inline, groups have a non-selectable heading"));
    {
        auto columns = row(16.f);

        auto vertical = std::make_unique<NavMenu>();
        vertical->mode(NavMenu::Mode::Vertical);
        vertical->active("dash");
        vertical->item("dash", "Dashboard", "D");
        NavMenuItem settings;
        settings.index = "settings";
        settings.title = "Settings";
        settings.icon  = "S";
        NavMenuItem advanced;
        advanced.index    = "advanced";
        advanced.title    = "Advanced";
        advanced.children = {leaf("flags", "Feature flags"), leaf("logs", "Logs")};
        settings.children = {leaf("profile", "Profile"), advanced};
        vertical->item(settings);
        NavMenuItem more;
        more.title    = "More";
        more.children = {leaf("about", "About"), leaf("archived", "Archived", true)};
        vertical->item(more);
        vertical->onSelect([report](std::string const& index, std::vector<std::string> const& path) {
            report("select", index, path);
        });
        vertical->onOpen([report](std::string const& index, std::vector<std::string> const& path) {
            report("open", index, path);
        });
        vertical->onClose([report](std::string const& index, std::vector<std::string> const& path) {
            report("close", index, path);
        });
        columns->add(std::move(vertical));

        auto collapsed = std::make_unique<NavMenu>();
        collapsed->mode(NavMenu::Mode::Vertical);
        collapsed->collapse(true);
        collapsed->active("dash");
        collapsed->item("dash", "Dashboard", "D");
        NavMenuItem settings2;
        settings2.index    = "settings";
        settings2.title    = "Settings";
        settings2.icon     = "S";
        settings2.children = {leaf("profile", "Profile"), leaf("choices", "Choices")};
        collapsed->item(settings2);
        collapsed->item("archive", "Archive", "A");
        collapsed->onSelect([report](std::string const& index, std::vector<std::string> const& path) {
            report("select", index, path);
        });
        columns->add(std::move(collapsed));

        body->add(std::move(columns));
    }

    body->add(std::move(status));
    body->add(caption("collapsed: click a submenu's glyph to open its popup; click outside to close"));
    return page("NavMenu", "Vertical and horizontal navigation menus with groups and submenus.", std::move(body), back);
}

// --------------------------------------------------------------- message box page

[[nodiscard]] std::unique_ptr<Widget> messageBoxPage(std::function<void()> back) {
    auto body = column(8.f);

    auto status = std::make_unique<Label>("last action: (none)");
    status->muted();
    Label* const statusLabel = status.get();

    auto report = [statusLabel](char const* kind, MessageBoxAction action, std::string const& input) {
        char const* name = action == MessageBoxAction::Confirm ? "confirm"
                         : action == MessageBoxAction::Cancel  ? "cancel"
                                                               : "close";
        std::string text = std::string{kind} + ": " + name;
        if (!input.empty()) {
            text += " (input: " + input + ")";
        }
        statusLabel->text(std::move(text));
    };

    auto add = [&body](std::string text, std::function<void()> onClick, Button::Type type) {
        auto button = std::make_unique<Button>(std::move(text), std::move(onClick));
        button->type(type);
        body->add(std::move(button));
    };

    body->add(caption("a message box opens above the window, blocks input to it and reports the action"));
    add(
        "Alert",
        [report] {
            MessageBoxOptions options;
            options.title    = "Notice";
            options.message  = "This is an alert message.";
            options.type     = MessageBoxType::Info;
            options.callback = [report](MessageBoxAction action, std::string const& input) {
                report("alert", action, input);
            };
            alert(std::move(options));
        },
        Button::Type::Default
    );
    add(
        "Confirm",
        [report] {
            MessageBoxOptions options;
            options.title             = "Confirm";
            options.message           = "Delete the file? This action cannot be undone.";
            options.type              = MessageBoxType::Warning;
            options.cancelButtonText  = "Cancel";
            options.confirmButtonText = "Delete";
            options.callback          = [report](MessageBoxAction action, std::string const& input) {
                report("confirm", action, input);
            };
            confirm(std::move(options));
        },
        Button::Type::Secondary
    );
    add(
        "Prompt",
        [report] {
            MessageBoxOptions options;
            options.title             = "Email";
            options.message           = "Enter your email address";
            options.showInput         = true;
            options.inputPlaceholder  = "you@example.com";
            options.inputValidator    = [](std::string const& value) { return value.find('@') != std::string::npos; };
            options.inputErrorMessage = "That is not an email address";
            options.callback          = [report](MessageBoxAction action, std::string const& input) {
                report("prompt", action, input);
            };
            prompt(std::move(options));
        },
        Button::Type::Secondary
    );
    add(
        "Error dialog",
        [report] {
            MessageBoxOptions options;
            options.title    = "Delete failed";
            options.message  = "The file is read-only and could not be removed.";
            options.type     = MessageBoxType::Error;
            options.callback = [report](MessageBoxAction action, std::string const& input) {
                report("error", action, input);
            };
            alert(std::move(options));
        },
        Button::Type::Secondary
    );

    body->add(std::move(status));
    body->add(caption("alert has only OK; confirm adds Cancel; prompt adds a validated input field"));
    return page("MessageBox", "Alert, confirm and prompt dialogs above the window.", std::move(body), back);
}

// --------------------------------------------------------------- colorpicker page

[[nodiscard]] std::string hexOf(Rgba color) {
    char buffer[16]{};
    std::snprintf(
        buffer,
        sizeof(buffer),
        "#%02X%02X%02X",
        static_cast<int>(std::lround(std::clamp(color.r, 0.f, 1.f) * 255.f)),
        static_cast<int>(std::lround(std::clamp(color.g, 0.f, 1.f) * 255.f)),
        static_cast<int>(std::lround(std::clamp(color.b, 0.f, 1.f) * 255.f))
    );
    return buffer;
}

[[nodiscard]] std::unique_ptr<Widget> colorPickerPage(std::function<void()> back) {
    auto body = column(8.f);

    auto status = std::make_unique<Label>("value: #409EFF");
    status->muted();
    Label* const statusLabel = status.get();

    body->add(caption("click the swatch: drag the square, hue strip and alpha strip, or type a hex value"));
    {
        auto samples = row(10.f);
        auto picker  = std::make_unique<ColorPicker>(Rgba::fromRgb(0x409EFF));
        picker->onChange([statusLabel](Rgba color) { statusLabel->text("value: " + hexOf(color)); });
        picker->onActiveChange([statusLabel](Rgba color) { statusLabel->text("active: " + hexOf(color)); });
        samples->add(std::move(picker));

        auto alpha = std::make_unique<ColorPicker>(Rgba::fromArgb(0x80409EFF));
        alpha->showAlpha(true);
        alpha->predefine({
            Rgba::fromRgb(0x409EFF),
            Rgba::fromRgb(0x67C23A),
            Rgba::fromRgb(0xE6A23C),
            Rgba::fromRgb(0xF56C6C),
        });
        alpha->onChange([statusLabel](Rgba color) { statusLabel->text("value: " + hexOf(color)); });
        samples->add(std::move(alpha));

        auto disabled = std::make_unique<ColorPicker>(Rgba::fromRgb(0x8A8F98));
        disabled->disabled(true);
        samples->add(std::move(disabled));
        body->add(std::move(samples));
    }
    body->add(std::move(status));

    body->add(caption("sizes: medium / small / mini"));
    {
        auto sizes = row(10.f);
        auto add   = [&sizes](ColorPicker::Size size) {
            auto picker = std::make_unique<ColorPicker>(Rgba::fromRgb(0x59A9FF));
            picker->size(size);
            sizes->add(std::move(picker));
        };
        add(ColorPicker::Size::Medium);
        add(ColorPicker::Size::Small);
        add(ColorPicker::Size::Mini);
        body->add(std::move(sizes));
    }

    body->add(caption("color-format: valueText() spells the bound colour in rgb / hsl / hsv / hex"));
    {
        auto formatted = std::make_unique<ColorPicker>(Rgba::fromRgb(0x409EFF));
        formatted->colorFormat(ColorPicker::Format::Rgb);
        formatted->showAlpha(true);
        ColorPicker* raw = formatted.get();
        formatted->onChange([raw, statusLabel](Rgba) { statusLabel->text("formatted: " + raw->valueText()); });
        body->add(std::move(formatted));
    }

    body->add(caption("from the spec builder"));
    {
        spec::Builder ui;
        ui.colorPicker(Rgba::fromRgb(0xE6A23C), [](ColorPicker& picker) { picker.size(ColorPicker::Size::Small); });
        body->add(ui.build());
    }

    return page("ColorPicker", "A swatch that opens a palette, hue and alpha picker.", std::move(body), back);
}

// --------------------------------------------------------------------- link page

[[nodiscard]] std::unique_ptr<Widget> linkPage(std::function<void()> back) {
    auto body = column(8.f);

    auto status = std::make_unique<Label>("clicked: (none)");
    status->muted();
    Label* const statusLabel = status.get();

    body->add(caption("a text-only link: accent colour, underline, runs its handler on click"));
    {
        auto links = row(10.f);
        links->add(std::make_unique<Link>("Open settings", [statusLabel] {
            statusLabel->text("clicked: Open settings");
        }));
        links->add(std::make_unique<Link>("Documentation", [statusLabel] {
            statusLabel->text("clicked: Documentation");
        }));
        body->add(std::move(links));
    }
    body->add(std::move(status));

    body->add(caption("without a handler it is just accent text"));
    {
        auto plain = std::make_unique<Link>("Not clickable");
        body->add(std::move(plain));
    }

    body->add(caption("from the spec builder"));
    {
        spec::Builder ui;
        ui.link("Reset password", [statusLabel] { statusLabel->text("clicked: Reset password"); });
        body->add(ui.build());
    }

    return page("Link", "A text-only link with an underline and a click handler.", std::move(body), back);
}

// ---------------------------------------------------------------- breadcrumb page

[[nodiscard]] std::unique_ptr<Widget> breadcrumbPage(std::function<void()> back) {
    auto body = column(8.f);

    auto status = std::make_unique<Label>("navigated to: (none)");
    status->muted();
    Label* const statusLabel = status.get();

    body->add(caption("click a link; the last item is the current page and stays muted"));
    {
        auto trail = std::make_unique<Breadcrumb>();
        trail->item("Home", [statusLabel] { statusLabel->text("navigated to: Home"); });
        trail->item("Library", [statusLabel] { statusLabel->text("navigated to: Library"); });
        trail->item("Components", [statusLabel] { statusLabel->text("navigated to: Components"); });
        trail->item("Breadcrumb");
        body->add(std::move(trail));
        body->add(std::move(status));
    }

    body->add(caption("a custom separator"));
    {
        auto arrow = std::make_unique<Breadcrumb>();
        arrow->separator(">");
        arrow->item("Root", [] {});
        arrow->item("Users", [] {});
        arrow->item("Profile");
        body->add(std::move(arrow));
    }

    body->add(caption("from the spec builder"));
    {
        spec::Builder ui;
        ui.breadcrumb({"Dashboard", "Settings", "Audio"}, [](Breadcrumb& trail) {
            trail.onItemClick(0, [] {});
            trail.onItemClick(1, [] {});
        });
        body->add(ui.build());
    }

    return page("Breadcrumb", "A trail of page names; the last item is the current page.", std::move(body), back);
}

// -------------------------------------------------------------------- router page

[[nodiscard]] std::unique_ptr<Widget> routerDemoPage(std::function<void()> back) {
    auto body = column(8.f);

    auto current = std::make_unique<Label>("route: overview");
    current->muted();
    Label* const routeLabel = current.get();

    auto          router = std::make_unique<Router>();
    Router* const nav    = router.get();

    body->add(
        caption("click a link: navigate(path, section, query) selects the page, scrolls to the id and carries data")
    );
    {
        auto links = row(6.f);
        links->add(std::make_unique<Button>("overview", [nav] { (void)nav->navigate("overview"); }));
        links->add(std::make_unique<Button>("settings/audio", [nav] { (void)nav->navigate("settings/audio"); }));
        links->add(std::make_unique<Button>("audio + volume + tab=2", [nav] {
            (void)nav->navigate(
                "settings/audio",
                "volume",
                {
                    {"tab", "2"}
            }
            );
        }));
        links->add(std::make_unique<Button>("missing/path", [nav] { (void)nav->navigate("missing/path"); }));
        body->add(std::move(links));
    }
    body->add(std::move(current));

    router->page("overview", [](Route const& route) {
        auto page = column(4.f);
        page->add(std::make_unique<Label>("Overview"));
        page->add(caption("the path selects this page; query and section ride on the route: " + route.toString()));
        return page;
    });
    router->page("settings/audio", [](Route const& route) {
        auto scroll = std::make_unique<ScrollView>();
        scroll->viewport(110.f);
        auto content = column(6.f);
        content->add(std::make_unique<Label>("Audio settings"));
        content->add(caption("tab = " + route.queryValue("tab").value_or("(none)")));
        for (int i = 0; i < 6; ++i) {
            content->add(std::make_unique<Label>("Volume line " + std::to_string(i)));
        }
        auto section = std::make_unique<Label>("Volume (the #volume section)");
        section->id("volume");
        content->add(std::move(section));
        scroll->content(std::move(content));
        auto page = column(6.f);
        page->add(std::move(scroll));
        page->add(caption(
            "navigating with path settings/audio, section volume and query tab=2 scrolls this list to the Volume line"
        ));
        return page;
    });
    router->fallback([](Route const& route) {
        auto page = column(4.f);
        page->add(std::make_unique<Label>("No page for '" + route.path + "'"));
        page->add(caption("the fallback page handles unknown paths"));
        return page;
    });
    router->onRouteChange([routeLabel](Route const& route) { routeLabel->text("route: " + route.toString()); });
    (void)router->navigate("overview");

    body->add(std::move(router));
    return page(
        "Router",
        "navigate(path, section, query) switches the page, scrolls to a section and carries query values.",
        std::move(body),
        back
    );
}

// ------------------------------------------------------------------------- window

[[nodiscard]] std::unique_ptr<Widget> makeDemoWindow() {
    auto  router   = std::make_unique<GalleryRouter>();
    auto* view     = router.get();
    auto  gotoPage = [view](std::size_t index) { view->show(index); };
    auto  back     = [view] { view->show(static_cast<std::size_t>(Page::Home)); };

    view->add(homePage(gotoPage));
    view->add(buttonsPage(back));
    view->add(inputPage(back));
    view->add(selectPage(back));
    view->add(checkboxPage(back));
    view->add(radioPage(back));
    view->add(textPage(back));
    view->add(widgetPage(back));
    view->add(switchPage(back));
    view->add(specPage(back));
    view->add(stylePage(back));
    view->add(gridPage(back));
    view->add(tablePage(back));
    view->add(scrollPage(back));
    view->add(badgePage(back));
    view->add(fieldPage(back));
    view->add(sliderPage(back));
    view->add(imagePage(back));
    view->add(customPage(back));
    view->add(routerDemoPage(back));
    view->add(breadcrumbPage(back));
    view->add(linkPage(back));
    view->add(colorPickerPage(back));
    view->add(messageBoxPage(back));
    view->add(navMenuPage(back));
    view->add(tooltipPage(back));
    view->add(tabsPage(back));
    view->add(collapsePage(back));
    return router;
}

void toggle() {
    if (modalVisible()) {
        closeModal();
        log().debug("demo: modal closing");
        return;
    }
    bool const shown = showModal(makeDemoWindow());
    log().debug("demo: modal shown={}", shown);
}

} // namespace

void install() {
    if (gKeyListener) {
        return;
    }
    (void)registerWidget<Gauge>("Gauge");
    auto& bus    = ll::event::EventBus::getInstance();
    auto& logger = BedrockUILib::getInstance().getSelf().getLogger();
    gKeyListener = bus.emplaceListener<ll::event::input::KeyInputEvent>([](ll::event::input::KeyInputEvent& event) {
        if (!event.isDown() || event.keyCode() != kToggleKeyCode) {
            return;
        }
        event.cancel();
        toggle();
    });
    // gJoinListener = bus.emplaceListener<ll::event::ClientJoinLevelEvent>(
    //     [](ll::event::ClientJoinLevelEvent&) { toggle(); }
    // );
    logger.info("demo installed: F6 opens the component gallery");
}

void uninstall() {
    (void)unregisterWidget("Gauge");
    auto& bus = ll::event::EventBus::getInstance();
    for (auto* listener : {&gKeyListener, &gJoinListener}) {
        if (*listener) {
            bus.removeListener(*listener);
            listener->reset();
        }
    }
    closeModal();
}

} // namespace bul::demo
