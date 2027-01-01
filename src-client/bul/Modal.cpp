// Public entry points of the modal window. The work is split by responsibility:
// the widget tree lives in src/bul/widget/, the drawing in gfx/GameCanvas.cpp
// and modal/ModalRender.cpp, and the placeholder scene lifecycle plus engine
// hooks in modal/ModalHost.cpp. This file is only the facade.

#include "bul/Modal.h"

#include <intrin.h>

#include <functional>
#include <string>
#include <utility>

#include "bul/modal/ModalInternal.h"

namespace bul {

bool showModal(std::unique_ptr<Widget> windowRoot) {
    // The caller's module owns the window and supplies its theme.
    void* const owner = detail::moduleOfAddress(_ReturnAddress());
    return detail::openWindow(std::move(windowRoot), owner);
}

namespace detail {

bool openWindow(std::unique_ptr<Widget> windowRoot, void* owner) {
    {
        std::lock_guard lock{mutex};
        if (state != Modality::Closed || scene) {
            return false;
        }
        hovered     = nullptr; // never keep a pointer into the previous tree
        focused     = nullptr;
        windowOwner = owner;
        messageBox.reset();
        messageBoxFocus = nullptr;
        root            = std::move(windowRoot);
    }
    if (!openHost()) {
        std::lock_guard lock{mutex};
        root.reset();
        windowOwner = nullptr;
        return false;
    }
    return true;
}

void processMessageBox() {
    MessageBoxAction                                          action{};
    std::string                                               input;
    std::function<bool(MessageBoxAction, std::string const&)> beforeClose;
    std::function<void(MessageBoxAction, std::string const&)> callback;
    {
        std::lock_guard lock{mutex};
        if (!messageBox || !messageBox->takeAction(action)) {
            return;
        }
        input       = messageBox->inputValue();
        beforeClose = messageBox->options().beforeClose;
        callback    = messageBox->options().callback;
    }
    if (beforeClose && !beforeClose(action, input)) {
        return; // the box stays open; a later action may close it
    }
    bool closeEmptyWindow = false;
    {
        std::lock_guard lock{mutex};
        if (!messageBox) {
            return;
        }
        Widget* const restore = messageBoxFocus != nullptr && inTree(messageBoxFocus) ? messageBoxFocus : nullptr;
        messageBoxFocus       = nullptr;
        // Move focus off the box while it is still alive: setFocus notifies the
        // old owner, and notifying a freed widget crashes.
        setFocus(restore);
        messageBox.reset();
        // A box shown without a window (root is null) opened the host for itself;
        // closing it closes that empty window too.
        closeEmptyWindow = root == nullptr;
    }
    if (closeEmptyWindow) {
        closeHost();
    }
    if (callback) {
        callback(action, input);
    }
}

} // namespace detail

void closeModal() { detail::closeHost(); }

bool modalVisible() { return detail::state != detail::Modality::Closed; }

bool editWindow(std::function<void(Widget&)> body) {
    if (!body) {
        return false;
    }
    std::lock_guard lock{detail::mutex};
    if (!detail::root || detail::state != detail::Modality::Open) {
        return false;
    }
    body(*detail::root);
    return true;
}

bool queryWindow(std::function<void(Widget const&)> body) {
    if (!body) {
        return false;
    }
    std::lock_guard lock{detail::mutex};
    if (!detail::root || detail::state != detail::Modality::Open) {
        return false;
    }
    body(*detail::root);
    return true;
}

void setTheme(Theme newTheme) {
    void* const     module = detail::moduleOfAddress(_ReturnAddress());
    std::lock_guard lock{detail::mutex};
    detail::setThemeOfModule(module, std::move(newTheme));
}

Theme theme() {
    void* const     module = detail::moduleOfAddress(_ReturnAddress());
    std::lock_guard lock{detail::mutex};
    return detail::themeOfModule(module);
}

} // namespace bul
