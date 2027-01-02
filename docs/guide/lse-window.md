# Window reference

A window is described as a regular object. This page provides a reference for objects; for the complete chain and a quick start guide, see [Script Support (LSE)](/zh/guide/lse).

## The shape

```js
ui.open({
  theme: { panel: "#101014" },        // optional: any subset of the theme tokens
  root: {                             // the tree; omit it when the document itself
    type: "column",                   // is a column (see below)
    gap: 8,
    children: [
      { type: "label", text: "Settings" },
      { type: "input", id: "nick", value: "Steve" },
      { type: "button", id: "ok", text: "OK" }
    ]
  }
});
```

The top level is `{ theme?: Theme, root: Node }`. A document that has `children`
but no `root` is wrapped in a vertical column, so `{ children: [...] }` is the
short form for a simple stack.

## Node types

| `type` | What it builds and the keys it reads |
| --- | --- |
| `label` (`text`) | A text block: `text`, `size`, `align`, `wrap`, `maxWidth`, `maxLines`, `elide`, `muted`, `color`, `lineSpacing`, `verticalAlign` |
| `button` | `text`, `variant` (`default` / `secondary` / `destructive` / `outline` / `link`), `size` (`xsmall` / `small` / `default` / `large`), `disabled` |
| `badge` | `text`, `variant` (`default` / `secondary` / `outline` / `destructive`) |
| `input` (`textfield`) | `value`, `placeholder`, `kind` (`text` / `password` / `search` / `file`), `maxLength`, `disabled`, `invalid`, `required`, `filePath`, `chooseText`, `emptyFileText` |
| `checkbox` | `text`, `checked`, `indeterminate`, `readOnly`, `disabled`, `invalid`, `required` |
| `switch` (`toggle`) | `text`, `checked`, `readOnly`, `disabled`, `invalid`, `required` |
| `select` (`dropdown`) | `placeholder`, `value`, `items: [{ value, label?, disabled? }]`, `disabled`, `required`, `open` |
| `slider` (`range`) | `text` (plain label), `min`, `max`, `step`, `value`, `disabled`, `readOnly`, `invalid`, `required` |
| `radio` (`radiogroup`) | `value`, `options: [{ value, text?, disabled? }]`, `direction` (`horizontal` / `vertical`), `gap`, `disabled`, `readOnly`, `invalid`, `required` |
| `image` | `source` (texture path or local file), `fit` (`contain` / `cover` / `stretch`), `tint` |
| `link` | `text`, `size` |
| `breadcrumb` | `separator`, `items: [string \| { text, value?, clickable? }]` (the last item is the current page) |
| `colorpicker` (`color-picker`) | `value`, `disabled`, `size` (`medium` / `small` / `mini`), `showAlpha`, `colorFormat` (`hex` / `rgb` / `hsl` / `hsv`), `predefine`, `clearText`, `confirmText` |
| `navmenu` (`nav-menu`) | `mode` (`vertical` / `horizontal`), `collapse`, `background`, `textColor`, `activeTextColor`, `active`, `opened`, `uniqueOpened`, `trigger` (`hover` / `click`), `hideDelay`, `router`, `collapseTransition`, `items: [{ index, title, icon, route, disabled, children }]` |
| `tooltip` | `content`, `placement`, `effect` (`dark` / `light`), `offset`, `showArrow`, `openDelay`, `hideAfter`, `enterable`, `manual`, `disabled`, `visible`, and the wrapped `trigger` node |
| `row` / `column` (`hstack` / `vstack` / `stack`) | Children on one axis: `gap`, `children`; a child's `stretch` shares the leftover space |
| `grid` | Equal cells: `columns`, `gap`, `children` |
| `scroll` (`scrollview`) | `viewport`, `wheelStep`, `scrollbar`, and either `content` (one node) or `children` |
| `field` | A label, a description and a control: `label`, `description`, `orientation`, `gap`, `disabled`, `invalid`, `required`, `control` |
| `table` | `columns` / `rows` (a number, or `{ value }` / `{ weight }`), `cells: [{ row, column, control }]`, `columnGap`, `rowGap`, `padding`, `cellPadding`, `border`, `borderColor` |

An unknown `type`, or a node that is not an object, fails the whole document and
`ui.lastError()` names the reason.

## Base properties

Every node accepts these on top of its own keys:

| Key | Meaning |
| --- | --- |
| `id` | The name commands and events use. A control without one still gets a generated `auto-N`, listed by `ui.ids()` |
| `className` | Selects stylesheet rules (`Panel.wide` matches `className: "panel wide"`) |
| `stretch` | Inside a row or column, the share of the leftover space this child takes |
| `margin` | Space kept around the node |
| `width`, `height` | A fixed box; otherwise the node measures itself |
| `minWidth`, `minHeight`, `maxWidth`, `maxHeight` | Bounds on that measure |
| `clickable` | Reports `click` events for a node that is not a button |
| `style` | A style object, below |

## The style object

`style` uses the stylesheet's own names, so it behaves exactly like a rule that
targets this one node:

| Group | Keys |
| --- | --- |
| Paint | `color`, `backgroundColor`, `borderColor`, `borderWidth`, `borderRadius`, `opacity` |
| Space | `padding`, `margin`, `gap`, `width`, `height`, `minWidth`, `minHeight`, `maxWidth`, `maxHeight` |
| Text | `fontSize`, `lineHeight`, `letterSpacing`, `textAlign`, `verticalAlign`, `fontWeight`, `fontStyle`, `textTransform`, `whiteSpace`, `obfuscated` |
| Layout | `visibility`, `display` |

The same names, with the same meaning, are documented under
[Style](/components/style); a node's `style` is the per-node form of it.

## Lengths and colours

A length is a number (GUI units) or a string with a unit: `"12px"`, `"1.5em"`,
`"2ex"`, `"50%"`, `"1cm"`, `"10mm"`, `"1in"`, `"12pt"`, `"1pc"`. `em` resolves
against the document's base font size, which is the theme's `fontSize`.

A colour is `"#RRGGBB"`, `"#AARRGGBB"`, or `[r, g, b]` / `[r, g, b, a]` with
components in 0..255.

## Theme tokens

`theme` (in `open`, or later through `ui.setTheme`) may name any subset of:

| Group | Tokens |
| --- | --- |
| Colours | `text`, `textMuted`, `panel`, `panelBorder`, `accent`, `primary`, `primaryHover`, `primaryText`, `button`, `buttonHover`, `secondary`, `secondaryHover`, `destructive`, `destructiveHover`, `destructiveText`, `input`, `inputHover`, `inputBorder`, `invalid` |
| Sizes | `fontScale`, `fontSize`, `gap`, `scrim`, `windowPadding`, `padding` |
| Style layer | `color`, `background`, `border`, `borderWidth`, `borderRadius`, `opacity`, `letterSpacing`, `bold`, `italic`, `obfuscated`, `textAlign`, `lineHeight`, `textTransform`, `whiteSpace`, `verticalAlign` |

A token that is not named keeps its current value. [Theming](/components/theming)
describes what each one paints.

## Example code

```js
const ui = require("mods/BUL-LegacyRemoteCallApi/lib/BedrockUILib.js");

ui.open({
  theme: { panel: "#101014", primary: "#3B82F6", fontSize: 10 },
  root: {
    type: "column",
    gap: 8,
    children: [
      { type: "label", text: "Join server", size: 1.3 },
      {
        type: "field",
        label: "Nickname",
        description: "Shown to other players.",
        required: true,
        control: { type: "input", id: "nick", placeholder: "Steve" }
      },
      { type: "checkbox", id: "remember", text: "Remember me" },
      {
        type: "row",
        gap: 8,
        children: [
          { type: "button", text: "Cancel", variant: "secondary", id: "cancel" },
          { type: "button", text: "Join", id: "join", stretch: 1 }
        ]
      }
    ]
  }
});
```
