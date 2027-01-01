// Message box host layer: the public entry points, the box's lifetime, and the
// callbacks. The dialog itself (drawing and input) is bul::MessageBox in the
// widget library; this file moves it in and out of the modal host and decides
// which module owns it.

#include "bul/MessageBox.h"

#include <intrin.h>

#include <utility>

#include "bul/modal/ModalInternal.h"

namespace bul {

namespace {

/// Installs `box` as the active layer. The caller holds the host lock and the
/// host is open. Focus moves to the box and is handed back when it closes.
bool installBoxLocked(std::unique_ptr<MessageBox> box) {
    if (!box || detail::messageBox != nullptr) {
        return false;
    }
    detail::messageBoxFocus = detail::focused;
    if (detail::hovered != nullptr) {
        detail::hovered->notifyHover(false);
        detail::hovered = nullptr;
    }
    detail::captured   = nullptr;
    detail::messageBox = std::move(box);
    detail::setFocus(detail::messageBox.get());
    return true;
}

} // namespace

bool showMessageBox(MessageBoxOptions options) {
    // The caller's module owns the dialog, the same way it owns a window.
    void* const owner      = detail::moduleOfAddress(_ReturnAddress());
    auto        box        = std::make_unique<MessageBox>(std::move(options));
    bool        needWindow = false;
    {
        std::lock_guard lock{detail::mutex};
        if (detail::state == detail::Modality::Closed) {
            needWindow = true;
        } else if (detail::state == detail::Modality::Open) {
            return installBoxLocked(std::move(box));
        } else {
            return false; // a window is closing
        }
    }
    if (!needWindow || !detail::openWindow(nullptr, owner)) {
        return false;
    }
    std::lock_guard lock{detail::mutex};
    return installBoxLocked(std::move(box));
}

bool alert(MessageBoxOptions options) {
    options.showCancelButton   = false;
    options.closeOnClickModal  = false;
    options.closeOnPressEscape = false;
    options.showInput          = false;
    return showMessageBox(std::move(options));
}

bool confirm(MessageBoxOptions options) {
    options.showCancelButton = true;
    options.showInput        = false;
    return showMessageBox(std::move(options));
}

bool prompt(MessageBoxOptions options) {
    options.showCancelButton = true;
    options.showInput        = true;
    return showMessageBox(std::move(options));
}

bool messageBoxVisible() {
    std::lock_guard lock{detail::mutex};
    return detail::messageBox != nullptr;
}

void closeMessageBox() {
    std::lock_guard lock{detail::mutex};
    if (detail::messageBox) {
        detail::messageBox->requestAction(MessageBoxAction::Close);
    }
}

} // namespace bul
