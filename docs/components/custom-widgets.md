# Custom widgets

Inherit `Widget`, draw through `Canvas`, and register the type so a spec tree can
create it by name and a stylesheet can select it.

## Code demo

```cpp
#include "bul/SpecBuilder.h"
#include "bul/Widget.h"

class Gauge : public bul::Widget {
public:
    static constexpr std::string_view kTypeName{"Gauge"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    Gauge& value(float next) noexcept {
        mValue = next;
        return *this;
    }

    [[nodiscard]] bul::Size measureContent(float, bul::Theme const&, bul::Canvas const&) const override {
        return {80.f, 8.f};
    }

    void paintContent(bul::Canvas& canvas, bul::Theme const& theme) const override {
        bul::Rect const box = bounds();
        bul::Widget::paintBox(canvas, box, 2.f, theme.panel, 1.f, 1.f);
        bul::Rect const bar{box.x + 1.f, box.y + 1.f, (box.width - 2.f) * mValue, box.height - 2.f};
        canvas.fill(bar, theme.accent, 1.f);
    }

private:
    float mValue{0.5f};
};

// Register once, when the mod loads:
bul::registerWidget<Gauge>("Gauge");

// Create it by name from a spec tree:
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.custom("Gauge", [](bul::Widget& widget) {
        static_cast<Gauge&>(widget).value(0.7f);
    });
});
```

The struct form of the tree works too:

```cpp
auto root = bul::spec::build(bul::spec::Stack{.children = {bul::spec::custom("Gauge")}});
```

A stylesheet selects it by the same name `typeName()` returns:

```cpp
sheet.type("Gauge").set({.accentColor = bul::Rgba::fromRgb(0x7CFC00)});
```

## API

### Widget hooks

| Member | Meaning |
| --- | --- |
| `typeName()` | The element name a stylesheet `type(...)` matches; it should equal the name the widget is registered under. |
| `measureContent(availableWidth, theme, canvas)` | Desired content size before margin and size constraints; `measure()` applies those for you. |
| `paintContent(canvas, theme)` | Draws inside `bounds()`; the theme already carries the widget's style, visibility, opacity and text format. |
| `hitTest(point)` | The widget under the pointer; override for containers or non-rectangular shapes. |
| `press(point)` / `drag(point)` / `release()` | Pointer input; returning true from `press` captures the pointer. |
| `activate()` / `activateAt(point)` | A click; the default runs the `onClick` callback. |
| `key(stroke)` / `acceptsTextInput()` / `textInput(text)` | Keyboard input; return true from `focusable()` to join the Tab order. |
| `state(name)` | State a `:pseudo` rule can test, beyond the built-in hover and focus. |
| `setHovered` / `setFocused` / `setControlState` | Host and container state pushed into the widget. |
| `children()` | Child widgets for containers, so structural selectors and layout work. |
| `paintOverlayContent` / `collectOverlays` / `overlayHitTest` / `dismissOverlay` | Popups painted above the tree. |

Drawing helpers: `Widget::paintBox` and `Widget::paintBorder` (a rounded box whose
fill is inset under the border), plus `Canvas::fill`, `outline`, `text` and `image`
with `pushClip` and `popClip`.

### Registry

| Function | Meaning |
| --- | --- |
| `registerWidget(name, factory)` | Registers a factory under a name; false when the name is empty, already taken or the factory is empty. |
| `registerWidget<T>(name)` | The same for a default-constructible widget class. |
| `unregisterWidget(name)` | Removes the registration; false when it was not registered. |
| `createWidget(name)` | Builds one instance; nullptr when the name is unknown. |
| `isWidgetRegistered(name)` / `registeredWidgets()` | Membership and the registered names in registration order. |

### Spec trees

| Member | Meaning |
| --- | --- |
| `ui.custom(type, configure)` | Builder: creates the registered type and applies `configure`; an unknown name adds nothing. |
| `spec::custom(type)` | Struct tree node created by registry name. |
| `ui.add(widget)` / `spec::factory(fn)` | Any widget, registered or not. |

## Other

### Composing controls from controls

A control does not have to draw everything itself. `Composite` is a base class
that owns one child tree and forwards measure, layout, paint, hit testing, the
wheel, focus and overlays to it, so a new control can be a row or column of
existing controls:

```cpp
class Counter : public bul::Composite {
public:
    Counter() {
        auto row    = std::make_unique<bul::Stack>(bul::Stack::Direction::Horizontal);
        auto value  = std::make_unique<bul::Label>("0");
        auto* shown = value.get();
        row->add(std::move(value));
        row->add(std::make_unique<bul::Link>("+1", [shown] { shown->text("1"); }));
        content(std::move(row));
    }

    static constexpr std::string_view kTypeName{"Counter"};
    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }
};
```

The child controls handle their own drawing, hover and clicks; the composite only
decides what it is made of. `Breadcrumb` is built this way: a horizontal `Stack` of
link `Button`s (`Button::Type::Link`) and muted `Label` controls. Registering a
composite works like registering any other custom widget.

### Inheriting a built-in widget

Built-in controls are ordinary classes, so a subclass can keep their behaviour
and override only what it changes:

```cpp
class StripedButton : public bul::Button {
public:
    using Button::Button;

    void paintContent(bul::Canvas& canvas, bul::Theme const& theme) const override {
        bul::Button::paintContent(canvas, theme);
        canvas.fill({bounds().x, bounds().y, 3.f, bounds().height}, theme.accent, 1.f);
    }
};
```

Read the base's state through its getters (`text()`, `disabled()`, `value()`,
...), call the base hook when the subclass should keep the original sizing or
drawing, and override `typeName()` when style rules should tell the subclass
apart from the base. A widget you wrote is an ordinary class too: another class
can inherit it the same way as long as you do not mark it `final`, and it can be
registered under its own name:

```cpp
bul::registerWidget<StripedButton>("StripedButton");
```

Registration is global and lives for the process (or until `unregisterWidget`), so
register on mod load or enable and unregister on disable. Widgets are built on the
calling thread; the registry itself is guarded by a lock, and `createWidget` runs a
factory outside that lock, so a factory may call the registry again.

## FAQ

**Do I have to register a widget to use it?** No. `Stack::add`, `ui.add(...)` and
`spec::factory(...)` take any `Widget`. Registration only adds name-based creation
through `createWidget` and `custom(...)`.

**Why does `ui.custom("Gauge")` add nothing?** The name was not registered yet, or
it differs in case. Unknown names are skipped silently.

**Do stylesheets apply to my widget?** Yes. Give `typeName()` the same string as the
registered name; rules such as `sheet.type("Gauge")` select it, and `:hover`,
`:focus`, `state(name)` and attribute selectors work as on built-in widgets. The
theme passed to `paintContent` already has the matched style applied.

**How do I make it interactive?** Override `press`, `drag` and `release`, or attach
`onClick(fn)`; the host routes the pointer, hover and focus. For keyboard input
return true from `focusable()` and override `key`.
