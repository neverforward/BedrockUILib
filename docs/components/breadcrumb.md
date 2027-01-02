# Breadcrumb

A trail of page names divided by a separator, like `Home / Settings / Audio`.

## Code demo

```cpp
#include "bul/Widget.h" // Breadcrumb and the other widgets

auto trail = std::make_unique<bul::Breadcrumb>();
trail->item("Home", [] { /* navigate home */ });
trail->item("Settings", [] { /* navigate to settings */ });
trail->item("Audio"); // the last item is the current page

// A different divider:
trail->separator(">");

// Or with the spec builder:
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.breadcrumb({"Home", "Settings", "Audio"}, [](bul::Breadcrumb& crumb) {
        crumb.onItemClick(0, [] { /* Home */ });
        crumb.onItemClick(1, [] { /* Settings */ });
    });
});
```

Or use a script:

```js
ui.open({
  root: {
    type: "breadcrumb",
    id: "trail",
    separator: ">",
    items: [
      { text: "Home", value: "home", clickable: true },
      { text: "Settings", value: "settings", clickable: true },
      { text: "Audio" }
    ]
  }
});
```

Clicking a linked item reports `{ type: "click", id: "trail", value: "home" }`.

## Preview

![A breadcrumb trail](/components/breadcrumb.webp)

## API

### Members

| Member | Meaning |
| --- | --- |
| `item(text, onClick = {})` | Appends an item; with a handler it is a link, unless it is the last item. |
| `separator(text)` / `separator()` | The divider drawn between items; `/` by default. |
| `onItemClick(index, fn)` | Replaces the handler of the item at `index`; does nothing out of range. |
| `items()` / `count()` / `clear()` | The trail. |
| `isLink(index)` | Whether that item has a handler and is not the current page. |

### Spec trees

| Member | Meaning |
| --- | --- |
| `ui.breadcrumb({...}, configure)` | Builder: creates a trail from the texts and runs `configure`. |
| `spec::Breadcrumb` | Struct node: `separator`, `items` (`{ text, onClick }` per item). |

## Other

The last item is the current page: a muted `Label` that never runs a click
handler. Earlier items with a handler are link `Button`s (`Button::Type::Link`,
`Size::XSmall`): plain text that turns accent while hovered and runs the handler
when clicked. Items without a handler are plain labels. With no links the widget
is not interactive at all.

`Breadcrumb` is a composite (see [Custom widgets](./custom-widgets)): its trail is
a horizontal `Stack` of link `Button`s and muted `Label` controls (the current
page and the separators), so each part draws and handles itself. Trail edits apply
on the next measure or layout, so a link's handler may edit the trail safely.

Items are laid out in one row with 4 units of horizontal and 2 units of vertical
padding each, the separator gets 2 units on each side, and the text uses 0.85 of
the theme's font scale. A style `color` overrides the text of all items; the rest
of the look follows the theme.

## FAQ

**Why does the last item not react to clicks?** It is the current page. Append
another item after it to turn it into a link.

**How do I change the separator?** `separator(">")`, or set `separator` on the
spec node.

**How do I attach a handler to an item?** Pass it to `item(text, fn)`, or call
`onItemClick(index, fn)` afterwards (which is also how the builder's `configure`
callback does it).
