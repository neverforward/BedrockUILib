# ColorPicker

A colour picker: a swatch button that opens a panel with a saturation/value
square, a hue strip, an optional alpha strip, the current colour as editable
hex text, predefine swatches and Clear / OK actions.

## Code demo

```cpp
#include "bul/Widget.h" // ColorPicker and the other widgets

auto picker = std::make_unique<bul::ColorPicker>(bul::Rgba::fromRgb(0x409EFF));
picker->showAlpha(true);
picker->colorFormat(bul::ColorPicker::Format::Rgb);
picker->predefine({
    bul::Rgba::fromRgb(0x409EFF),
    bul::Rgba::fromRgb(0x67C23A),
    bul::Rgba::fromRgb(0xE6A23C),
});
picker->onChange([](bul::Rgba color) { /* the committed value */ });
picker->onActiveChange([](bul::Rgba color) { /* the colour shown while dragging */ });
```

Or with the spec builder:

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.colorPicker(bul::Rgba::fromRgb(0x409EFF), [](bul::ColorPicker& picker) {
        picker.size(bul::ColorPicker::Size::Small);
        picker.showAlpha(true);
        picker.colorFormat(bul::ColorPicker::Format::Hex);
    });
});
```

Or use a script:

```js
ui.open({
  root: {
    type: "colorpicker",
    id: "accent",
    value: "#409EFF",
    size: "small",
    showAlpha: true,
    colorFormat: "hex",
    predefine: ["#409EFF", "#67C23A", "#E6A23C"]
  }
});
```

A committed colour reports `{ type: "change", id: "accent", value: "#59A9FFFF" }`;
`ui.setValue` and `ui.getValue` use the same `#RRGGBB` / `#AARRGGBB` text.

## Preview

![The color picker panel with its hue strip and value field](/components/color_picker.webp)

## API

### Members

| Member | Meaning |
| --- | --- |
| `value(Rgba)` / `value()` | The bound colour. A programmatic write does not fire `onChange`. |
| `clear()` / `empty()` | Clears the bound colour (transparent black) and fires `onChange` unless disabled. |
| `disabled(bool)` / `disabled()` | A disabled picker does not open, focus or accept input. |
| `size(Size)` / `size()` | Trigger size: `Medium` (26), `Small` (22) or `Mini` (18). |
| `showAlpha(bool)` / `showAlpha()` | Adds the alpha strip; the value keeps an alpha channel when on. |
| `colorFormat(Format)` / `colorFormat()` | How `valueText()` spells the colour. |
| `predefine(colors)` / `predefine()` | Swatches shown at the top of the panel. |
| `onChange(fn)` | Fires when the bound value changes (OK, Clear). |
| `onActiveChange(fn)` | Fires whenever the colour shown in the panel changes while dragging. |
| `open(bool)` / `open()` | Opens or closes the panel programmatically. |
| `valueText()` | The bound colour as text in `colorFormat` (empty when cleared). |
| `clearText(text)` / `confirmText(text)` | The two action labels (`Clear` / `OK` by default). |
| `apply(spec::ColorPicker const&)` | Applies a spec node. |

### Format

| Value | Without alpha | With alpha |
| --- | --- | --- |
| `Hex` | `#RRGGBB` | `#RRGGBBAA` |
| `Rgb` | `rgb(r, g, b)` | `rgba(r, g, b, a)` |
| `Hsl` | `hsl(h, s%, l%)` | `hsla(h, s%, l%, a)` |
| `Hsv` | `hsv(h, s%, v%)` | `hsva(h, s%, v%, a)` |

### Spec trees

| Member | Meaning |
| --- | --- |
| `ui.colorPicker(value, configure)` | Builder: creates the picker and runs `configure`. |
| `spec::ColorPicker` | Struct node: `value`, `disabled`, `size`, `showAlpha`, `colorFormat`, `predefine`, `clearText`, `confirmText`, `onChange`, `onActiveChange`. |

## Other

The trigger is a square swatch: click it to open the panel, click it again (or
click outside, or press Escape) to close without committing. Inside the panel:

- drag the saturation/value square and the hue strip (and the alpha strip when
  shown); every change fires `onActiveChange`;
- click a predefine swatch to make it the active colour;
- the value field always shows the colour currently in the panel and follows it
  while dragging; click it to edit the hex text (`#RRGGBB` or `#RRGGBBAA`), typing
  replaces the shown value, then press Enter; Backspace edits the text;
- **Clear** clears the bound colour; **OK** (or Enter) commits the active colour
  and fires `onChange`.

The panel is an overlay, like `Select`'s popup: it is painted above the whole
tree and claims the pointer while open.

## FAQ

**Why doesn't dragging fire `onChange`?** Dragging changes the active colour
(`onActiveChange`); the bound value changes only when you confirm with OK, so a
slow picker can be cancelled with Escape or a click outside.

**How do I show the colour as text somewhere else?** `valueText()` formats the
bound value according to `colorFormat`, e.g. `rgb(64, 158, 255)` or
`#409EFF`.

**How do I support transparency?** Turn on `showAlpha(true)`: the panel gains the
alpha strip and the bound colour keeps its alpha (hex gains `AA`, other formats
gain an alpha component).
