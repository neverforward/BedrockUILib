# Commands

The plugin talks to the window through one object, obtained once:

```js
const ui = require("mods/BUL-LegacyRemoteCallApi/lib/BedrockUILib.js");
```

Every command that can fail answers `false` or an empty value, and
`ui.lastError()` says why. Nothing throws: a stale id, a wrong kind of node or a
second window is a `false`, not an exception in the script engine.

## Window

| Call | Parameters | Returns |
| --- | --- | --- |
| `ui.open(document)` | the [window document](/guide/lse-window) | `true`, or `false` when a window is already open or the document is invalid |
| `ui.close()` | - | `true` while a window was open |
| `ui.isOpen()` | - | whether a window is up |

Opening replaces nothing: `close()` first, or reuse the open window with the
widget commands.

## Events

| Call | Returns |
| --- | --- |
| `ui.pollEvent()` | the oldest [event](/guide/lse-events), or `null` |
| `ui.pollEvents()` | every queued event, possibly `[]` |

Both are safe when no window is open.

## Widgets

The id is the one from the document (a control without an `id` gets `auto-N`).

| Call | Parameters | Returns |
| --- | --- | --- |
| `ui.setText(id, text)` | id, string | `true` for a label, button, badge, input, link or slider |
| `ui.getText(id)` | id | the current text, `""` when the id is unknown |
| `ui.setValue(id, value)` | id, string | `true` for an input, select, radio group or color picker (`#RRGGBB` / `#AARRGGBB`); a slider takes a number string |
| `ui.getValue(id)` | id | the value; a checkbox or switch answers `"true"` / `"false"`, a color picker `#RRGGBB` / `#AARRGGBB`, a slider a number string, a link its text and a navmenu its active index |
| `ui.setChecked(id, checked)` | id, boolean | `true` for a checkbox or switch |
| `ui.getChecked(id)` | id | whether it is on, `false` when unknown |
| `ui.setEnabled(id, enabled)` | id, boolean | `true` for a button, input, checkbox, switch, slider, select, radio group, field, color picker or tooltip |
| `ui.exists(id)` | id | whether the id is in the open window |
| `ui.ids()` | - | every id in the open window, sorted |

Disabling a `field` disables its children too; a command on a child still answers
`true`. Commands take effect at once - the next frame shows them - and run under
the host's tree lock, so they cannot land in the middle of a frame or outlive the
widget tree.

## Theme

| Call | Parameters | Returns |
| --- | --- | --- |
| `ui.setTheme(document)` | any subset of the [theme tokens](/guide/lse-window#theme-tokens) | `true` |
| `ui.getTheme()` | - | the current theme object, or `null` without a window |

`setTheme` applies to the open window; the tokens not named keep their value.

## Meta

| Call | Returns |
| --- | --- |
| `ui.lastError()` | why the last call failed, `""` when it did not |
| `ui.apiVersion()` | the generation of this API (currently `1`) |
| `ui.version()` | the BedrockUILib version the companion mod was built against |

`apiVersion` is what a plugin should branch on: it changes when the API does,
while `version` follows the library's release.

## Limits

- One window at a time; `open` answers `false` while one is up.
- A document nests at most 32 levels, and a call whose argument count does not
  match the function is dropped.
- An argument of the wrong kind decodes to that type's default; an unknown word
  in an enum key falls back to the key's default.
- Events must be polled on the game thread; commands are not meant to be called
  from another thread.
- A table addresses at most 64 rows or columns.

The native side of all of this is `bul::editWindow` / `bul::queryWindow`; see
[Scripting (LSE)](/guide/lse#the-c-side).
