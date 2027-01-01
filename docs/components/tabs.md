# Tabs

A tabbed container: a strip of tab labels with a content area that shows the
active pane's widget. Tabs can be plain, card or border-card styled, placed on
any side (`Top` / `Right` / `Bottom` / `Left`), stretched, closed, added, and
each pane can be disabled or created lazily.

## Code demo

```cpp
#include "bul/Widget.h" // Tabs and the other widgets

auto tabs = std::make_unique<bul::Tabs>();
tabs->type(bul::Tabs::Type::Card);
tabs->tabPosition(bul::Tabs::Position::Top);
tabs->editable(true); // adds the + button and close buttons

auto pane = [](std::string text) { return std::make_unique<bul::Label>(std::move(text)); };
tabs->pane("user", "User", pane("User settings"));
tabs->pane("config", "Config", pane("General configuration"), true); // disabled
tabs->pane("task", "Task", pane("Background tasks"));

tabs->beforeLeave([](std::string const& next, std::string const& current) {
    return true; // return false to keep the current tab
});
tabs->onTabClick([](std::string const& name) {});
tabs->onTabChange([](std::string const& activeName) {});
tabs->onTabRemove([](std::string const& name) {});
tabs->onTabAdd([](std::string const& name) {});
tabs->onEdit([](std::string const& name, bul::Tabs::Edit edit) {});
```

Or with the spec builder:

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.tabs([](bul::Tabs& tabs) {
        tabs.pane("one", "One", std::make_unique<bul::Label>("First pane"));
        tabs.pane("two", "Two", std::make_unique<bul::Label>("Second pane"));
    });
});
```

## API

### Options

| Member | Meaning | Default |
| --- | --- | --- |
| `active(name)` / `active()` | The active tab's name (bound value); programmatic writes do not fire events. | first pane's name |
| `currentName()` | Read-only alias of the active name. | — |
| `defaultValue(name)` / `defaultValue()` | Preferred initial active tab when panes are added before an active tab is chosen explicitly. | — |
| `type(Type)` / `type()` | `Default`, `Card` or `BorderCard`. | `Default` |
| `closable(bool)` / `closable()` | Shows a close button on every tab. | `false` |
| `addable(bool)` / `addable()` | Shows the add (`+`) button; clicking it adds a new tab. | `false` |
| `editable(bool)` / `editable()` | Turns on both closing and adding tabs. | `false` |
| `tabPosition(Position)` / `tabPosition()` | Where the tab strip sits: `Top`, `Right`, `Bottom` or `Left`. | `Top` |
| `stretch(bool)` / `stretch()` | Tabs share the header's full width (Top / Bottom) or height (Left / Right). | `false` |
| `beforeLeave(fn)` | `bool(next, current)`: return `false` to block switching tabs. | — |
| `tabindex(int)` / `tabindex()` | Focus order hint for the tab strip. | `0` |

### Events

| Event | Fires with |
| --- | --- |
| `onTabClick(fn)` | The clicked tab's name (disabled tabs do not fire). |
| `onTabChange(fn)` | The newly active tab's name, when it changes. |
| `onTabRemove(fn)` | The removed tab's name. |
| `onTabAdd(fn)` | The new tab's name. |
| `onEdit(fn)` | `(name, Edit::Add / Edit::Remove)`. |

### Panes

| Member | Meaning |
| --- | --- |
| `pane(name, label, content = nullptr, disabled = false)` | Adds a tab and its pane content widget. |
| `pane(Pane)` | Adds a pane from a struct: `name`, `label`, `content`, `factory`, `disabled`, `closable`, `lazy`. |
| `content(name, unique_ptr<Widget>)` | Sets or replaces a pane's content. |
| `content(name, factory)` | Sets a factory that builds the content on first activation (with `lazy`). |
| `tabClosable(name, bool)` | Shows a close button on just that tab. |
| `label(name, text)` | Changes a tab's label. |
| `remove(name)` | Removes a pane; an active pane hands activity to its neighbour. |
| `count()` | Number of panes. |

### Builder

| Member | Meaning |
| --- | --- |
| `ui.tabs(configure)` | Creates a `Tabs` and runs `configure` (add panes there). |

## Other

- **Plain style** has a separator line along the content edge of the header and a
  two-unit active indicator on the active tab: under the label for top/bottom,
  beside it for left/right. Active labels use the accent colour; hovered labels
  do too.
- **Card** draws each tab as a bordered cell and merges the active tab into the
  content box. **Border-card** frames the whole control: a header strip in the
  button surface and a panel content area.
- **Editable** shows a `+` button at the end of the header; clicking it adds a
  tab named `tab-N` with the label `New Tab` and makes it active. Close buttons
  (`×`) appear on closable tabs; removing the active tab selects the next
  enabled neighbour.
- **Keyboard**: when the tab strip has focus, Left / Up and Right / Down move to
  the previous / next enabled tab, Home / End jump to the first / last enabled
  tab. Disabled tabs are skipped.
- Clicking a tab fires `onTabClick`; switching the active tab checks
  `beforeLeave` and then fires `onTabChange`. `beforeLeave` does not block the
  programmatic `active(name)`.
- Only the active pane's widget is laid out, painted, hit-tested and offered
  focus/overlays/wheel events. Inactive pane widgets are kept alive for later
  activation but are detached from the widget tree, so focus, hover and pointer
  capture are released when switching away. Lazy panes build their content the
  first time they become active.
- Not modelled: transition animations, custom add/close icon slots, label slots,
  and exposing the internal nav/bar refs.

## FAQ

**How do I add a tab with my own name or content later?** Call `pane(Pane)` with
`name`, `label` and `content` (or `factory`), or use `content(name, ...)` to set
the widget of an existing pane.

**How do I keep a close button on only one tab?** Leave `closable(false)` and
call `tabClosable("name", true)` for that pane.

**Why did a tab not switch when clicked?** It is disabled, or `beforeLeave`
returned `false` for that switch.

**How do the added tabs get named?** The add button creates `tab-1`, `tab-2`, ...
with the label `New Tab`; you can rename it with `label(name, text)`.
