# Script Support (LSE)

::: warning
This section is for a supporting mod
[BUL-LegacyRemoteCallApi](https://github.com/neverforward/BUL-LegacyRemoteCallApi)的内容
:::


## System Requirements

- Minecraft Bedrock Edition GDK client (1.26.60.x) with LeviLamina client 26.60.x
- [LegacyScriptEngine](https://github.com/LiteLDev/LegacyScriptEngine) and [this mod](https://github.com/neverforward/BUL-LegacyRemoteCallApi)) must be installed

## Commands

| Function | Description |
| --- | --- |
| `ui.open(document)` | Create and display a window using an object |
| `ui.close()` | Close the window (same effect as Esc) |
| `ui.isOpen()` | Check if a window is currently open |
| `ui.pollEvent()` / `ui.pollEvents()` | Retrieve a single event or all events from the queue |
| `ui.setText(id, text)` | Values of labels, buttons, badges, text fields, links and sliders |
| `ui.getText(id)` | Current text |
| `ui.setValue(id, value)` | Text fields, drop-down lists, radio button groups, colour pickers and sliders |
| `ui.getValue(id)` | Its value; toggles return `"true"` / `"false"` |
| `ui.setChecked(id, checked)` | Checkboxes, toggles |
| `ui.getChecked(id)` | Whether the checkbox or toggle is enabled |
| `ui.setEnabled(id, enabled)` | Enable or disable the control (along with its child controls) |
| `ui.exists(id)` / `ui.ids()` | Whether the ID is in the window, and all IDs |
| `ui.setTheme(document)` | Replace theme token |
| `ui.getTheme()` | Current theme object |
| `ui.lastError()` | Reason for failure on the last call; `""` is returned on success |
| `ui.apiVersion()` / `ui.version()` | API version and the corresponding BedrockUILib version at compile time |

## Limitations

- The entire tree is rebuilt upon opening: Afterward, use commands to modify individual controls; do not rely on reopening to update them.
- Documents can have up to 32 levels of nesting; tables can address up to 64 rows or columns.
- Events must be polled on the game thread; the interface will display normally even without polling, but input will not be received.

Documentation formats (node types, basic properties, style objects, theme tokens), event shapes for each type, and the complete command list are available in the README of the accompanying project:

- [BUL-LegacyRemoteCallApi (English)](https://github.com/neverforward/BUL-LegacyRemoteCallApi#readme)
- [BUL-LegacyRemoteCallApi (Chinese)](https://github.com/neverforward/BUL-LegacyRemoteCallApi/blob/main/README.zh.md)
