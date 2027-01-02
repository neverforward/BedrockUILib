# Link

A text-only link: accent text with an underline, and a click handler.

## Code demo

```cpp
#include "bul/Widget.h" // Link and the other widgets

auto link = std::make_unique<bul::Link>("Open settings", [] {
    // navigate or open something
});
```

Or with the spec builder:

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.link("Reset password", [] { /* ... */ });
});
```

Or use a script:

```js
ui.open({
  root: { type: "link", id: "settings", text: "Open settings", size: 1 }
});
```

Clicking the link reports `{ type: "click", id: "settings" }`.

## Preview

![A text-only link](/components/link.webp)

## API

### Members

| Member | Meaning |
| --- | --- |
| `Link(text, onClick = {})` | Creates the link; without a handler it is plain accent text. |
| `text(value)` / `text()` | The label. |
| `onClick(fn)` | Replaces the click handler. |
| `size(scale)` / `size()` | Font scale relative to the theme's base text size; 1 by default. |

### Spec trees

| Member | Meaning |
| --- | --- |
| `ui.link(text, onClick, configure)` | Builder: creates the link and runs `configure`. |
| `spec::Link` | Struct node: `text`, `onClick`. |

## Other

The label is drawn in the theme's accent colour with a 1-unit underline below it;
hovering makes the underline fully opaque. The link is not focusable and has no
keyboard activation. Its padding is 2 units horizontally and 1 vertically, the
text uses the theme's font scale, and a style `color` overrides the accent;
a style `background` or `border` gives it a surface.

## FAQ

**Why does my link not respond?** It has no handler. Pass one to the constructor,
`onClick(fn)`, or `ui.link(text, fn)`.

**How do I change its colour?** Set the style `color` (or a theme token), which
overrides the accent.

**Can a link navigate a `Router`?** Yes: capture the router and call
`navigate(path, section, query)` in the handler.
