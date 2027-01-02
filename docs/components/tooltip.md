# Tooltip

A text bubble shown beside a control on hover (or on demand). A `Tooltip`
wraps one trigger widget and forwards pointer, keyboard and text input to it,
so wrapping a control does not change how it works.

## Code demo

```cpp
#include "bul/Widget.h" // Tooltip and the other widgets

auto tip = std::make_unique<bul::Tooltip>(
    std::make_unique<bul::Button>("Hover me", [] {})
);
tip->content("Top Left tooltip text");
tip->placement(bul::Tooltip::Placement::TopStart);
tip->effect(bul::Tooltip::Effect::Dark);
tip->openDelay(0.2f);  // seconds
tip->hideAfter(1.5f);  // seconds, 0 = never
```

Or with the spec builder:

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.tooltip("Hover me", "Tip text", [](bul::Tooltip& tip) {
        tip.placement(bul::Tooltip::Placement::Top);
        tip.effect(bul::Tooltip::Effect::Light);
    });
});
```

Or use a script:

```js
ui.open({
  root: {
    type: "tooltip",
    id: "tip",
    content: "Top Start tooltip text",
    placement: "top-start",
    effect: "dark",
    openDelay: 0.2,
    hideAfter: 1.5,
    trigger: { type: "button", id: "hover-me", text: "Hover me" }
  }
});
```

## Preview

![A tooltip bubble shown above a control](/components/tooltip.webp)

## API

### Options

| Member | Meaning | Default |
| --- | --- | --- |
| `content(text)` / `contentText()` | Bubble text; wrapped to a maximum width, `\n` starts a new line | — |
| `effect(Effect)` / `effect()` | `Dark` or `Light` bubble theme | `Dark` |
| `placement(Placement)` / `placement()` | Where the bubble sits: `Top`, `TopStart`, `TopEnd`, `Bottom`, `BottomStart`, `BottomEnd`, `Left`, `LeftStart`, `LeftEnd`, `Right`, `RightStart`, `RightEnd` | `Bottom` |
| `visible(bool)` / `visible()` | Shows or hides the bubble (`value` / `v-model`); `show()` / `hide()` are shorthand | `false` |
| `disabled(bool)` / `disabled()` | A disabled tooltip never shows, by hover or by `visible(true)` | `false` |
| `offset(float)` | Extra distance between the control and the bubble | `0` |
| `showArrow(bool)` / `showArrow()` | Draws the pointer arrow on the bubble | `true` |
| `openDelay(seconds)` / `openDelay()` | Wait after hover before the bubble appears (0 = immediately) | `0` |
| `hideAfter(seconds)` / `hideAfter()` | Auto-hide the bubble this long after it appears (0 = never); it reopens after the pointer leaves and enters again | `0` |
| `manual(bool)` / `manual()` | Hover does not show or hide the bubble; use `visible` | `false` |
| `enterable(bool)` / `enterable()` | The pointer may move into the bubble to keep the tooltip open | `true` |

### Members

| Member | Meaning |
| --- | --- |
| `Tooltip(trigger)` | Wraps `trigger`; a null trigger paints nothing. |
| `content(Widget)` / `content()` | Inherited from `Composite`: replaces or returns the wrapped trigger. |
| `children()` | The wrapped trigger. |
| `bubbleRect()` / `arrowRect()` | Geometry of the bubble and arrow after the last layout. |

### Builder

| Member | Meaning |
| --- | --- |
| `ui.tooltip(triggerText, content, configure)` | Adds a label wrapping a tooltip; `configure` may set placement, effect, delays and the rest. |
| `ui.add(std::make_unique<bul::Tooltip>(trigger))` | Wraps any widget built by hand. |

## Other

- Placement follows the wrapped control's bounds: `*-start` aligns the bubble's
  start edge with the control, `*-end` its end edge, and the plain placements
  centre it on that axis. The arrow is always on the bubble side facing the
  control and follows the control's centre, clamped to the bubble.
- While the bubble is shown it is an overlay painted above the window. With
  `enterable(true)` the bubble claims the pointer (like a popup), so moving the
  pointer from the control into the bubble keeps the tooltip open; with
  `enterable(false)` leaving the control hides it.
- Wrapping a control keeps it interactive: pointer presses, drags, releases,
  clicks, hover, keyboard focus, keys, typed text, wheel and focus cycling are
  forwarded to the wrapped widget, and its own events still fire.
- The hover show/hide timers advance on the pointer samples the host sends each
  frame while the tooltip is hovered, so the open delay and auto-hide count
  from the frame the pointer entered or the bubble appeared.
- Not modelled: CSS transition animations, positioning-engine options, per-popup
  class names and a separate tabindex; the bubble is drawn by the control itself
  and keyboard focus follows the wrapped widget.

## FAQ

**Why doesn't my tooltip show on hover?** It is `disabled`, or `manual(true)`
was set (hover is ignored then), or `openDelay` has not elapsed yet.

**Why did the bubble disappear while the pointer was still nearby?** With
`hideAfter` set it hides itself after that time; move the pointer off and back
onto the control to show it again.

**Can I put a tooltip around an Input or a Button?** Yes: wrap it with
`std::make_unique<bul::Tooltip>(std::move(control))`. Clicks, drags, focus,
typing and wheel events are forwarded to the wrapped control.
