# NavMenu

A navigation menu: a vertical list or a horizontal bar of leaf items, groups
and submenus. Vertical menus expand submenus inline; horizontal menus (and a
collapsed vertical menu) open submenus as overlay popups, on hover or click.

## Code demo

```cpp
#include "bul/Widget.h" // NavMenu and the other widgets

auto menu = std::make_unique<bul::NavMenu>();
menu->mode(bul::NavMenu::Mode::Horizontal);
menu->trigger(bul::NavMenu::Trigger::Hover);
menu->active("home");

bul::NavMenuItem work;
work.index = "work";
work.title = "My work";
bul::NavMenuItem more;
more.index    = "more";
more.title    = "More";
more.children = {{.index = "more-1", .title = "Option A"}, {.index = "more-2", .title = "Option B"}};
work.children = {{.index = "work-1", .title = "Option 1"}, {.index = "work-2", .title = "Option 2"}, more};

menu->item("home", "Processing");
menu->item(work);
menu->item("messages", "Messages", {}, true); // disabled
menu->onSelect([](std::string const& index, std::vector<std::string> const& path) {
    // path = the item's index path from the root, e.g. {"work", "more", "more-1"}
});
menu->onOpen([](std::string const& index, std::vector<std::string> const& path) {});
menu->onClose([](std::string const& index, std::vector<std::string> const& path) {});
```

Or with the spec builder:

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.navMenu([](bul::NavMenu& menu) {
        menu.item("home", "Processing");
        menu.item("orders", "Orders");
        menu.onSelect([](std::string const& index, std::vector<std::string> const&) {});
    });
});
```

Or use a script:

```js
ui.open({
  root: {
    type: "navmenu",
    id: "menu",
    mode: "horizontal",
    trigger: "hover",
    active: "home",
    items: [
      { index: "home", title: "Processing" },
      { index: "work", title: "My work", children: [
        { index: "work-1", title: "Option 1" },
        { index: "work-2", title: "Option 2" }
      ]},
      { index: "messages", title: "Messages", disabled: true }
    ]
  }
});
```

Selecting an item reports `{ type: "select", id: "menu", value: "work-1", path: ["work", "work-1"] }`;
submenus report `submenu-open` / `submenu-close` with the same `value` and `path`.

## Preview

![Horizontal and vertical navigation menus with submenus](/components/nav_menu.webp)

## API

### Menu options

| Member | Meaning |
| --- | --- |
| `mode(Mode)` / `mode()` | `Vertical` (default) or `Horizontal`. |
| `collapse(bool)` / `collapse()` | Collapses a vertical menu to glyphs (each item's `icon`, or the first character of its title). Ignored for horizontal menus. |
| `background(Rgba)` | Menu background (defaults to the theme's button surface; popups use the panel surface when unset). |
| `textColor(Rgba)` | Normal item text. |
| `activeTextColor(Rgba)` | Selected item text (and the horizontal underline). |
| `active(std::string)` / `active()` | The selected item (`default-active`); programmatic writes do not fire `onSelect`. |
| `opened(indices)` / `opened()` | Programmatically opened submenus (`default-openeds`). |
| `uniqueOpened(bool)` / `uniqueOpened()` | Keeps only one submenu open at a time. |
| `trigger(Trigger)` / `trigger()` | What opens a popup: `Hover` (default) or `Click` (horizontal / collapsed menus only). |
| `hideDelay(seconds)` / `hideDelay()` | Hover mode only: how long a popup (or nested popup) waits before closing once the pointer leaves it, so the pointer can cross the gap between an item and its popup. `0.3` seconds by default; `0` closes immediately. |
| `router(bool)` / `router()`, `attachRouter(Router&)` | Router mode: selecting an item navigates the attached `Router` to the item's `route` (or its `index` when `route` is empty). |
| `collapseTransition(bool)` / `collapseTransition()` | Accepted for API compatibility; collapsing happens immediately. |
| `open(index)` / `close(index)` | Expands or collapses one submenu by index, firing `onOpen` / `onClose`. |

### Events

| Event | Fires with |
| --- | --- |
| `onSelect(fn)` | The selected leaf's index and index path. |
| `onOpen(fn)` | The opened submenu's index and index path. |
| `onClose(fn)` | The closed submenu's index and index path. |

### Items

| Member | Meaning |
| --- | --- |
| `item(NavMenuItem)` | Adds a leaf, submenu or group from a struct. |
| `item(index, title, icon = {}, disabled = false, route = {})` | Adds one leaf item. |
| `subMenu(NavMenuItem)` | Adds a submenu (an entry with children). |
| `group(title, items = {})` | Adds a non-selectable group heading followed by its items. |

`NavMenuItem` fields: `index` (unique for items and submenus), `title`, `icon`
(short glyph drawn before the title and alone when collapsed), `route` (path for
router mode), `disabled`, and `children`. An entry with children is a submenu; an
entry with children and an empty index is a group.

### Spec trees

| Member | Meaning |
| --- | --- |
| `ui.navMenu(configure)` | Builder: creates the menu and runs `configure`. |
| `spec::NavMenu` | Struct node: `mode`, `collapse`, `background`, `textColor`, `activeTextColor`, `active`, `opened`, `uniqueOpened`, `trigger`, `hideDelay`, `router`, `collapseTransition`, `items`, `onSelect`, `onOpen`, `onClose`. |

## Other

- **Vertical** menus expand submenus inline on click; children are indented and
  stay open until clicked again (or closed with `uniqueOpened`). Disabled items
  and group headings ignore clicks.
- **Horizontal** menus lay items left to right; a submenu opens a popup panel
  under the item. With `Trigger::Hover` the popup follows the pointer, including
  nested submenus (each opens a panel to the right of its row), and waits
  `hideDelay` (0.3 s by default) before closing when the pointer leaves it, so
  the pointer can cross the gap between an item and its popup; with
  `Trigger::Click` a click opens it and a click outside closes it. The selected
  item gets an underline.
- **Collapsed vertical** menus show one glyph per top-level item; clicking a
  submenu's glyph opens its children as a popup to the right.
- While a popup is open the menu claims the pointer (like `Select`), so a click
  outside closes the popup instead of activating the control behind it, and
  Escape closes it (`dismissOverlay`).
- Popup rows are not clipped by the menu's bounds; they are painted above the
  window as overlays.

## FAQ

**Why doesn't my hover-mode submenu stay open?** Hover popups close after
`hideDelay` (0.3 s by default) once the pointer leaves the menu and its popups;
use `hideDelay` to tune it, `hideDelay(0)` to close at once, or
`trigger(Trigger::Click)` if the popup should stay until a click.

**How do I select an item from code?** `active(index)` only changes the
highlight; to act like a click, call `menu.activateAt(...)` or run your own
selection logic from `onSelect` and keep `active(index)` in sync.

**How do I navigate pages?** Attach your `Router` (`attachRouter(router)`), call
`router(true)`, and give items a `route` (or use their index as the path).
