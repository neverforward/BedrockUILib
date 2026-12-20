# Scroll

A container with a scrollbar

## Code demo

```cpp
auto list = std::make_unique<bul::Stack>(bul::Stack::Direction::Vertical);
for (int i = 1; i <= 20; ++i) {
    list->add(std::make_unique<bul::Label>("Row " + std::to_string(i)));
}

auto view = std::make_unique<bul::ScrollView>();
view->viewport(120.f); // the visible height
view->content(std::move(list));
view->scrollBy(24.f);  // programmatic scroll

// Wider content scrolls sideways too; the bar appears when it overflows:
auto row = std::make_unique<bul::Stack>(bul::Stack::Direction::Horizontal);
for (int i = 1; i <= 10; ++i) {
    row->add(std::make_unique<bul::Button>("Item " + std::to_string(i), [] {}));
}
auto sideways = std::make_unique<bul::ScrollView>();
sideways->fixedWidth(220.f);
sideways->content(std::move(row));
sideways->scrollByX(24.f); // or Shift+wheel, or drag the bottom bar
```

Or with a spec tree

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.scroll(
        120.f,
        [&] {
            for (int i = 1; i <= 20; ++i) {
                ui.label("Row " + std::to_string(i));
            }
        },
        [](bul::ScrollView& view) { view.scrollBy(24.f); }
    );
});
```


Or use a script

```js
const rows = [];
for (let i = 1; i <= 20; ++i) rows.push({ type: "label", text: "Row " + i });

ui.open({ root: { type: "scroll", viewport: 120, children: rows } });
```

## Preview

![A container with a scrollbar](/components/scroll.webp)

## API

### Members

| Member | Meaning |
| --- | --- |
| `content(child)` | The single content widget, usually a `Stack`. |
| `viewport(n)` | Height of the visible window; `0` (the default) means "as tall as the content", which never scrolls vertically. |
| `scrollbar(bool)` | Draws the bars; on by default. Each bar appears on its own when the content overflows that axis. |
| `scrollTo(value)` / `scrollBy(delta)` / `offset()` | Programmatic vertical scrolling; the offset is clamped to `content - viewport`. |
| `scrollToX(value)` / `scrollByX(delta)` / `offsetX()` | Programmatic horizontal scrolling; the offset is clamped to the same rule. |
| `contentHeight()` / `scrollable()` | Measured content height, and whether anything is hidden vertically. |
| `contentWidth()` / `scrollableX()` | Measured content width, and whether anything is hidden horizontally. |
| `wheelStep(n)` | Distance one wheel notch scrolls; 24 units by default. |

## Other

### Layout

A bar only appears on the axis whose content overflows, and it takes room from
the content: the lane is 2 units wide and the content keeps another 4 units of
gutter, so text and controls never sit on the bar. A bar is a plain 2-unit
rectangle on a subtle track. That means a vertical bar
narrows the content and a horizontal bar shortens it; the view measures again
until the bars settle, so a horizontal bar that eats height can bring up the
vertical bar too. Without overflow there is no lane on that axis and the content
uses the full width/height.

### Scrollbar

Both bars are solved by `layout::scrollThumb`, so each shrinks with the visible
fraction and slides with the offset. The content is painted inside
`Canvas::pushClip`, so rows at the edge are cut by the viewport instead of
bleeding over it; the game canvas maps that to the engine's clipping rectangle.

The bars are interactive: pressing the thumb drags along that axis, pressing the
lane jumps to that position and keeps dragging. The press captures the pointer, so
the content under the bar does not receive the drag.

### Wheel

The wheel is routed by the host: it is offered to the widget under the pointer,
bubbles through the containers above it, and a `ScrollView` scrolls one
`wheelStep` per notch. Shift+wheel arrives as `wheelX` and scrolls the horizontal
axis; a view that only scrolls sideways also answers the plain wheel.

## FAQ

**Why does a scroll view never scroll vertically?** `viewport(n)` defaults to `0`,
which means "as tall as the content", so nothing is hidden vertically; give it a
real height or let the window clamp it. Horizontally there is no viewport setting:
the bar appears whenever the content is wider than the view.

**How far does one wheel notch move?** One `wheelStep`, 24 units by default;
`wheelStep(n)` changes it.

**How do I scroll from code?** `scrollTo(value)`, `scrollBy(delta)` and `offset()`
for the vertical axis; `scrollToX(value)`, `scrollByX(delta)` and `offsetX()` for
the horizontal one. Both offsets are clamped to `content - viewport`.
