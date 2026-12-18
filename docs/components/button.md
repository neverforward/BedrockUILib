# Button

Triggers an action

## Code demo

```cpp
auto button = std::make_unique<bul::Button>("Apply", [] { /* the action */ });
button->type(bul::Button::Type::Secondary);
button->size(bul::Button::Size::Small);
```

The spec layer builds the same thing:

```cpp
ui.button("Delete", [] {}, [](bul::Button& button) {
    button.type(bul::Button::Type::Destructive);
});
```


Or use a script

```js
ui.open({ root: { type: "button", text: "Delete", variant: "destructive", size: "small" } });
```

## Preview

![Triggers an action](/components/buttons.webp)

## API

### Types

The type picks the surface, the label colour and the border.

| Type | Surface | Label | Border |
| --- | --- | --- | --- |
| `Default` | `primary`, `primaryHover` while hovered | `primaryText` | the surface colour |
| `Secondary` | `secondary`, `secondaryHover` | `text` | `panelBorder` |
| `Destructive` | `destructive`, `destructiveHover` | `destructiveText` | `destructive` |
| `Outline` | transparent, `buttonHover` while hovered | `text`, `accent` while hovered | `panelBorder`, `accent` while hovered |
| `Link` | none | `text`, `accent` while hovered | none |

### Sizes

`Size` changes the text scale and the padding, not the colour. The height below is
what the default 9-unit font produces; a style `padding` replaces both paddings.

| Size | Text scale | Horizontal padding | Vertical padding | Height |
| --- | --- | --- | --- | --- |
| `XSmall` | 0.8 | 6 | 1 | about 9 |
| `Small` | 0.9 | 8 | 3 | about 14 |
| `Default` | 1.0 | 10 | 5 | 19 |
| `Large` | 1.15 | 14 | 8 | about 26 |

### Members

| Member | Meaning |
| --- | --- |
| `Button(text, onClick)` | The label and the action; the callback may be empty. |
| `type(Type)` / `type()` | The variant above. |
| `size(Size)` / `size()` | The size profile above. |
| `disabled(true)` / `disabled()` | Stops clicks, fades everything to half alpha and leaves the focus order; a `Field` can impose it too. |
| `activate()` | Runs the action if the button is enabled; what a click does. |
| `state(name)` | Answers `disabled`, so `:disabled` rules apply. |

## Other

### Layout

The measured size is the label plus the size profile's padding: width is the text
width plus two horizontal paddings, height one line plus two vertical paddings.
The style properties win over the profile: `padding` sets its own padding, `width`
/ `height` fix the box, `margin` reserves space around it.

### Appearance

`type` supplies colours from the theme; a style can replace any of them:

- `backgroundColor` paints the fill (also on `Outline` and `Link`, which are
  otherwise transparent),
- `color` paints the label,
- `borderColor` / `borderWidth` draw the outline, `borderRadius` rounds it,
- `padding`, `margin`, `width`, `height`, `fontSize` change the geometry,
- `opacity`, `visibility` and `display` behave as on every widget.

Hover comes from the host reporting the pointer. Because a rule is resolved
against the widget, `:hover` is enough to shade the button without a callback:

```cpp
bul::setStyleSheet(bul::StyleSheet{
    {"Button.danger", {.backgroundColor = bul::Rgba::fromRgb(0xE5484D)}},
    {"Button.danger:hover", {.backgroundColor = bul::Rgba::fromRgb(0xC93C41)}},
});
```

A disabled button paints at half alpha and ignores clicks; a click on it does not
even move focus.

### Keyboard

A button is a pointer target today: the host delivers clicks to the widget under
the pointer, and the button itself does not join the focus order or handle key
strokes, so Tab skips it and Space/Enter do nothing. Controls that edit state,
such as `Checkbox`, `Switch`, `Select` and `Input`, do handle their keys; the
button is the one control without keyboard activation.

### Theming

| Token | Where it shows |
| --- | --- |
| `primary`, `primaryHover`, `primaryText` | the default button |
| `secondary`, `secondaryHover` | the secondary button |
| `destructive`, `destructiveHover`, `destructiveText` | the destructive button |
| `buttonHover` | the outline button under the pointer |
| `panelBorder` | the outline and secondary borders |
| `accent` | the outline border and the link label under the pointer |
| `text` | the secondary, outline and link labels |

## FAQ

**How do I colour a button without adding a type?** Set `backgroundColor` and
`color` in its style, or write a rule such as `Button.danger`.

**Why does Tab skip a button?** A button is a pointer target today: it does not
join the focus order and has no key handling, so Space and Enter do nothing.

**How do I make a button fill a row?** A `Stack` column stretches its children
across the width, so no extra work is needed; a `Row` keeps the measured width.
