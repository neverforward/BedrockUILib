#pragma once

#include <functional>
#include <memory>

#include "bul/Theme.h"
#include "bul/Widget.h"

namespace bul {

/// Shows `root` as a modal window and returns false when a window is already
/// open or the client is not ready. The library owns everything below this call:
/// the placeholder scene that provides focus/cursor ownership, the rendering
/// hook that replaces the scene's own drawing, the backdrop, input capture, and
/// the queue-aware close. The caller only builds a widget tree.
bool BUL_API showModal(std::unique_ptr<Widget> root);

/// Closes the current modal window, if any.
void BUL_API closeModal();

[[nodiscard]] bool BUL_API modalVisible();

/// Runs `body` on the open window's widget tree while the host holds the lock it
/// also holds while drawing and closing, so a change cannot land in the middle of
/// a frame and the tree cannot disappear under the call. Returns false when no
/// window is open. This is the door a script binding (or any consumer that has to
/// change a widget from another thread) should use instead of keeping a
/// `Widget*` alive.
bool BUL_API editWindow(std::function<void(Widget&)> body);

/// The read-only counterpart of `editWindow`.
bool BUL_API queryWindow(std::function<void(Widget const&)> body);

/// Replaces the visual tokens used by the modal host. Every module has its own
/// theme: the call changes the theme of the calling module only, and a window
/// paints with the theme of the module that opened it. A module that never calls
/// this uses `Theme::neutral()`.
void BUL_API setTheme(Theme theme);

/// The theme of the calling module (its neutral default until it sets one).
[[nodiscard]] Theme BUL_API theme();

} // namespace bul
