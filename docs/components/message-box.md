# MessageBox

Alert, confirm and prompt dialogs: a dimmed screen, a centred dialog with an
optional icon, a close button, an optional input field with validation, and
Cancel / Confirm buttons. The dialog opens above the current window, blocks
input to it, and reports which action closed it.

## Code demo

```cpp
#include "bul/MessageBox.h"

bul::MessageBoxOptions options;
options.title    = "Confirm";
options.message  = "Delete the file? This action cannot be undone.";
options.type     = bul::MessageBoxType::Warning;
options.callback = [](bul::MessageBoxAction action, std::string const& input) {
    // action is Confirm, Cancel or Close; input is the field's text (empty
    // when the dialog has no input)
};

bul::confirm(std::move(options));
```

Prompt with an input and validation:

```cpp
bul::MessageBoxOptions options;
options.title             = "Email";
options.message           = "Enter your email address";
options.inputPlaceholder  = "you@example.com";
options.inputValidator    = [](std::string const& value) {
    return value.find('@') != std::string::npos;
};
options.inputErrorMessage = "That is not an email address";
options.callback          = [](bul::MessageBoxAction action, std::string const& input) { /* ... */ };

bul::prompt(std::move(options));
```

`showMessageBox(options)` opens the dialog with exactly the options given;
`alert(options)` sets only the confirm button, no mask or Escape close and no
input; `confirm(options)` sets the cancel and confirm buttons and no input;
`prompt(options)` also sets the confirm defaults and enables the input.

## Preview

![A message box dialog with its icon and buttons](/components/message_box.webp)

## API

### Options

| Option | Meaning | Default |
| --- | --- | --- |
| `title` | Title line at the top of the dialog | — |
| `message` | Message text; wrapped to the dialog width, `\n` starts a new line | — |
| `type` | Icon beside the message: `None`, `Success`, `Info`, `Warning` or `Error` | `None` |
| `showClose` | Shows the close button in the top-right corner | `true` |
| `showCancelButton` | Shows the cancel button | `false` (`true` for `confirm` and `prompt`) |
| `showConfirmButton` | Shows the confirm button | `true` |
| `cancelButtonText` | Text of the cancel button | `Cancel` |
| `confirmButtonText` | Text of the confirm button | `OK` |
| `distinguishCancelAndClose` | By default a dismiss (close button, mask click, Escape) reports `Cancel` while a cancel button is shown and `Close` otherwise; `true` always reports `Close` | `false` |
| `closeOnClickModal` | Clicking outside the dialog closes it | `true` (`false` for `alert`) |
| `closeOnPressEscape` | Escape closes the dialog | `true` (`false` for `alert`) |
| `showInput` | Shows a single-line input field | `false` (`true` for `prompt`) |
| `inputPlaceholder` | Placeholder shown while the input is empty | — |
| `inputValue` | Initial text of the input | — |
| `inputValidator` | `bool(std::string const&)`: returns true when valid; false shows `inputErrorMessage` and blocks Confirm | — |
| `inputErrorMessage` | Text shown under an invalid input | `Input is invalid!` |
| `center` | Centres the title, message and buttons instead of left / right aligning them | `false` |
| `callback` | `void(MessageBoxAction, std::string const&)`: runs after the box closes, with the action and the input text | — |
| `beforeClose` | `bool(MessageBoxAction, std::string const&)`: runs before closing; return `false` to keep the dialog open | — |

### Functions

| Function | Meaning |
| --- | --- |
| `showMessageBox(options)` | Opens the dialog above the current window (opening a window for it when none is open); returns `false` when the client is not ready or a box is already open. |
| `alert(options)` / `confirm(options)` / `prompt(options)` | Convenience forms that fill in the defaults listed above. |
| `messageBoxVisible()` | Whether a message box is open. |
| `closeMessageBox()` | Closes the open box with the `Close` action (runs `beforeClose` and `callback` like any other close). |

### Types

| Type | Values |
| --- | --- |
| `MessageBoxAction` | `Confirm`, `Cancel`, `Close` |
| `MessageBoxType` | `None`, `Success`, `Info`, `Warning`, `Error` |

## Other

- The box is painted above the window (and above any open popup) with a dim
  layer over the whole screen. Input to the window behind it is blocked until it
  closes; the window's focus is restored afterwards.
- The close button, a mask click and Escape report the dismiss action (see
  `distinguishCancelAndClose`); the Cancel button reports `Cancel`; the Confirm
  button (or Enter) reports `Confirm`.
- With `showInput`, clicking the field starts editing: typed text, Backspace,
  Delete, Left / Right / Home / End, Ctrl+V and Ctrl+A / Ctrl+C / Ctrl+X follow
  the same clipboard path as `Input`. Enter confirms, Escape closes.
- With `inputValidator`, validation runs while editing and when Confirm is
  pressed; an invalid input keeps the dialog open with the error text and the
  field still editable.
- There is no HTML message rendering, no per-part class names, and no hash-change
  close: the dialog is drawn by the widget kit itself.

## FAQ

**Why does `showMessageBox` return false?** The client is not ready yet, a window
is closing, or another message box is already open (only one box can be open at
a time; close it first).

**How do I get the prompt's text?** The `callback` (and `beforeClose`) receive
the input value as their second argument, both at close time.

**Can `beforeClose` keep the dialog open?** Yes: return `false` and the box stays
open with its current text; the action is dropped.

**How do I change the dialog's colours?** It uses the theme of the module that
opened it, like a window; call `setTheme` in that module to change the palette.
