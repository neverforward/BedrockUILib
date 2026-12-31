#pragma once

#include "bul/widget/MessageBox.h"

namespace bul {

/// Opens a message box above the current window. When no window is open a
/// window is opened for it, with the calling module's theme. Returns false when
/// the client is not ready or a message box is already open.
///
/// The box is not part of the window's tree: it is painted above everything and
/// claims all input until it closes. `callback` / `beforeClose` receive the
/// action and the input value.
bool BUL_API showMessageBox(MessageBoxOptions options);

/// Like `showMessageBox`, with the alert defaults applied: only the confirm
/// button, and neither a mask click nor Escape closes it.
bool BUL_API alert(MessageBoxOptions options);

/// Like `showMessageBox`, with the confirm defaults applied: both the cancel and
/// the confirm button, no input.
bool BUL_API confirm(MessageBoxOptions options);

/// Like `showMessageBox`, with the prompt defaults applied: both buttons and an
/// input field.
bool BUL_API prompt(MessageBoxOptions options);

[[nodiscard]] bool BUL_API messageBoxVisible();

/// Closes the open message box with the `Close` action, running `beforeClose`
/// and `callback` like any other close.
void BUL_API closeMessageBox();

} // namespace bul
