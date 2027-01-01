# Collapse

A stack of collapsible panels: every item is a header row with a title and an
expand indicator (a chevron that points right when collapsed and down when
expanded) plus an optional content widget shown while the item is expanded. In
accordion mode only one item stays open at a time.

## Code demo

```cpp
#include "bul/Widget.h" // Collapse and the other widgets

auto collapse = std::make_unique<bul::Collapse>();
collapse->accordion(false); // true allows only one open item
collapse->expandIconPosition(bul::Collapse::IconPosition::Right);

auto body = [](std::string text) { return std::make_unique<bul::Label>(std::move(text)); };
collapse->item("consistency", "Consistency", body("Consistent within the interface."));
collapse->item("feedback", "Feedback", body("Show the result of every action."));
collapse->item("disabled", "Disabled", body("Cannot be opened."), true);
collapse->activeNames({"consistency"});

collapse->beforeCollapse([](std::vector<std::string> const& next, std::vector<std::string> const& current) {
    return true; // return false to keep the current state
});
collapse->onChange([](std::vector<std::string> const& activeNames) {});
```

Or with the spec builder:

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.collapse([](bul::Collapse& collapse) {
        collapse.item("one", "One", std::make_unique<bul::Label>("First panel"));
        collapse.item("two", "Two", std::make_unique<bul::Label>("Second panel"));
        collapse.activeNames({"one"});
    });
});
```

## Pictrue
![](/components/collapse.webp)

## API

### Options

| Member | Meaning | Default |
| --- | --- | --- |
| `accordion(bool)` / `accordion()` | Only one item can be expanded at a time; enabling it keeps the first active name. | `false` |
| `expandIconPosition(IconPosition)` / `expandIconPosition()` | Which side of the header holds the expand indicator: `Left` or `Right`. | `Right` |
| `activeNames(names)` / `activeNames()` | The expanded item names (bound value). In accordion mode at most one name is kept. Programmatic writes do not fire events. | empty |
| `setActiveNames(names)` | Alias of `activeNames(names)`. | — |
| `beforeCollapse(fn)` | `bool(next, current)`: return `false` to block the change. | — |

### Events

| Event | Fires with |
| --- | --- |
| `onChange(fn)` | The expanded names after a change; in accordion mode the vector holds zero or one name. |

### Items

| Member | Meaning |
| --- | --- |
| `item(name, title, content = nullptr, disabled = false)` | Adds an item with a unique name, header title, optional body widget and disabled flag. |
| `item(Item)` | Adds an item from a struct: `name`, `title`, `content`, `icon`, `disabled`. |
| `title(name, text)` | Changes an item's header text. |
| `content(name, unique_ptr<Widget>)` | Sets or replaces an item's body widget. |
| `icon(name, text)` | Replaces the chevron with custom icon text drawn in the indicator slot. |
| `disabled(name, bool)` | Disables or enables an item. |
| `remove(name)` | Removes an item; its name is dropped from the active list. |
| `count()` | Number of items. |
| `isActive(name)` | Whether that item is currently expanded. |

### Builder

| Member | Meaning |
| --- | --- |
| `ui.collapse(configure)` | Creates a `Collapse` and runs `configure` (add items there). |

## Other

- Header rows are `max(24, line height + 12)` tall and stack vertically inside
  the widget bounds, with a 1-unit separator under every item. Expanded bodies
  are inset 12 units on both sides with 8 units of room below.
- The expand indicator is a thin chevron pointing right when collapsed and down
  when expanded. Hovering or focusing a header fills it with the button surface
  and switches its text and indicator to the accent colour; disabled headers
  fade their text and ignore clicks and keyboard focus.
- Clicking a header (or pressing Enter / Space on a focused header) toggles that
  item through `beforeCollapse` and then `onChange`. Programmatic
  `activeNames` / `setActiveNames` never fire events.
- Keyboard: when the Collapse has focus, Up / Down move between enabled headers
  (disabled items are skipped) and Home / End jump to the first / last enabled
  header. `setFocused(true)` puts the focus on the first enabled header.
- Only expanded items are live: their content widgets are laid out, painted,
  hit-tested and offered focus, overlays and wheel events. Collapsed content
  widgets are kept alive but detached from the widget tree, so focus, hover and
  pointer capture are released when an item collapses.
- Adding an item whose name is already active expands it right away; names set
  with `activeNames(names)` before the items are added apply once those items
  arrive.
- Not modelled: transition animations, custom title widget slots, exposing
  individual header elements, and promise-based async cancellation for
  `beforeCollapse` (the hook is synchronous).

## FAQ

**How do I open a panel initially?** Call `activeNames({"name"})`; it works both
before and after adding the items.

**How do I allow only one open panel?** Call `accordion(true)`; setting several
active names keeps only the first.

**Why did clicking a header do nothing?** It is disabled, or `beforeCollapse`
returned `false` for that change.

**How do I show my own expand icon?** Call `icon(name, "+")` (any short text
glyph); it replaces the rotating chevron in the indicator slot, and
`expandIconPosition` still controls which side the slot is on.

**How do I react to a change?** `onChange(fn)` receives the new active names
vector; accordion mode passes an empty vector or a one-name vector.
