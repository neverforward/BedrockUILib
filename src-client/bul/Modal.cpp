// Public entry points of the modal window. The work is split by responsibility:
// the widget tree lives in src/bul/widget/, the drawing in gfx/GameCanvas.cpp
// and modal/ModalRender.cpp, and the placeholder scene lifecycle plus engine
// hooks in modal/ModalHost.cpp. This file is only the facade.

#include "bul/Modal.h"

#include <intrin.h>

#include <utility>

#include "bul/modal/ModalInternal.h"

namespace bul {

bool showModal(std::unique_ptr<Widget> windowRoot) {
    // The caller's module owns the window and supplies its theme.
    void* const owner = detail::moduleOfAddress(_ReturnAddress());
    {
        std::lock_guard lock{detail::mutex};
        if (detail::state != detail::Modality::Closed || detail::scene) {
            return false;
        }
        detail::hovered     = nullptr; // never keep a pointer into the previous tree
        detail::focused     = nullptr;
        detail::windowOwner = owner;
        detail::root        = std::move(windowRoot);
    }
    if (!detail::openHost()) {
        std::lock_guard lock{detail::mutex};
        detail::root.reset();
        detail::windowOwner = nullptr;
        return false;
    }
    return true;
}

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
