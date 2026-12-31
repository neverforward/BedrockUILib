#include "bul/modal/ModalInternal.h"

#include <algorithm>
#include <string>
#include <vector>

#include <windows.h>

#include "ll/api/event/EventBus.h"
#include "ll/api/event/input/KeyInputEvent.h"
#include "ll/api/event/input/MouseInputEvent.h"

#include "mc/client/game/ClientInstance.h"
#include "mc/client/gui/GuiData.h"
#include "mc/client/input/KeyboardManager.h"
#include "mc/deps/core/math/Vec2.h"
#include "mc/deps/input/MouseAction.h"

#include "bul/platform/Clipboard.h"
#include "bul/platform/FileDialog.h"

namespace bul::detail {

namespace {

// mc/deps/input/Keyboard.h
constexpr int kBackspaceKey = 8;
constexpr int kTabKey       = 9;
constexpr int kReturnKey    = 13;
constexpr int kEscapeKey    = 27;
constexpr int kSpaceKey     = 32;
constexpr int kEndKey       = 35;
constexpr int kHomeKey      = 36;
constexpr int kLeftKey      = 37;
constexpr int kUpKey        = 38;
constexpr int kRightKey     = 39;
constexpr int kDownKey      = 40;
constexpr int kDeleteKey    = 46;
constexpr int kKeyA         = 65;
constexpr int kKeyC         = 67;
constexpr int kKeyV         = 86;
constexpr int kKeyX         = 88;

bool isDown(int virtualKey) { return (GetKeyState(virtualKey) & 0x8000) != 0; }

/// Engine key code -> the logical key a widget understands.
[[nodiscard]] Key keyOf(int code) noexcept {
    switch (code) {
    case kBackspaceKey:
        return Key::Backspace;
    case kDeleteKey:
        return Key::Delete;
    case kLeftKey:
        return Key::Left;
    case kRightKey:
        return Key::Right;
    case kUpKey:
        return Key::Up;
    case kDownKey:
        return Key::Down;
    case kSpaceKey:
        return Key::Space;
    case kHomeKey:
        return Key::Home;
    case kEndKey:
        return Key::End;
    case kReturnKey:
        return Key::Enter;
    case kTabKey:
        return Key::Tab;
    case kEscapeKey:
        return Key::Escape;
    case kKeyA:
        return Key::A;
    default:
        return Key::None;
    }
}

/// Tab / Shift+Tab: the focus order is the tree's `collectFocusables` order.
void cycleFocus(int direction) {
    std::lock_guard lock{mutex};
    if (state != Modality::Open || !root) {
        return;
    }
    std::vector<Widget*> focusables;
    root->collectFocusables(focusables);
    if (focusables.empty()) {
        return;
    }
    auto const count = static_cast<int>(focusables.size());
    auto const it    = std::find(focusables.begin(), focusables.end(), focused);
    int const  current =
        it == focusables.end() ? (direction > 0 ? -1 : count) : static_cast<int>(it - focusables.begin());
    int const next = ((current + direction) % count + count) % count;
    setFocus(focusables[static_cast<std::size_t>(next)]);
}

/// The topmost open popup, or nullptr. The pointer stays valid while the window
/// is open, like `focused`.
[[nodiscard]] Widget* topOverlay() {
    std::lock_guard lock{mutex};
    if (!root) {
        return nullptr;
    }
    std::vector<Widget*> overlays;
    root->collectOverlays(overlays);
    return overlays.empty() ? nullptr : overlays.back();
}

/// Ctrl+C and Ctrl+X. The clipboard is platform glue, so it lives here and not in
/// the widget: the tree only exposes selection text and text insertion.
void copySelection(Widget* target, bool cut) {
    queueEdit([target, cut] {
        std::string const selected = target->selectedText();
        if (selected.empty()) {
            return;
        }
        platform::setClipboardText(selected);
        if (cut) {
            target->textInput(std::string_view{});
        }
    });
}

void routeKey(int code) {
    bool const ctrl  = isDown(VK_CONTROL);
    bool const shift = isDown(VK_SHIFT);

    if (code == kTabKey && !ctrl) {
        // Tab closes an open popup before moving focus, like a browser does.
        if (Widget* overlay = topOverlay()) {
            overlay->dismissOverlay();
        }
        cycleFocus(shift ? -1 : 1);
        return;
    }

    Widget* target = nullptr;
    {
        std::lock_guard lock{mutex};
        if (state != Modality::Open) {
            return;
        }
        dropStalePointers();
        target = focused;
    }
    if (!target) {
        return;
    }

    if (ctrl) {
        switch (code) {
        case kKeyA:
            queueEdit([target, shift] { target->key(KeyStroke{Key::A, true, shift}); });
            return;
        case kKeyC:
            copySelection(target, false);
            return;
        case kKeyX:
            copySelection(target, true);
            return;
        case kKeyV:
            queueEdit([target] { target->textInput(platform::clipboardText()); });
            return;
        default:
            break;
        }
    }

    Key const key = keyOf(code);
    if (key == Key::None) {
        return;
    }
    queueEdit([target, stroke = KeyStroke{key, ctrl, shift}] { target->key(stroke); });
}

} // namespace

// ---------------------------------------------------------------- platform keyboard
//
// Drawing a caret is not enough: the engine only delivers typed text (and drives
// the IME) while a screen owns the platform keyboard, so the host claims it for
// the focused field and releases it again when focus leaves or the window closes.

void releaseTextKeyboard() {
    if (client == nullptr || !keyboardOwned) {
        return;
    }
    keyboardOwned  = false;
    auto& keyboard = client->getKeyboardManager();
    keyboard.disableKeyboard();
    keyboard.releaseKeyboardOwnership();
    log().debug("bul: text keyboard released");
}

void syncTextKeyboard() {
    if (client == nullptr) {
        return;
    }
    Widget* const target = focused;
    bool const    wanted = target != nullptr && target->acceptsTextInput() && state == Modality::Open;

    if (keyboardOwned && !wanted) {
        releaseTextKeyboard();
    }
    if (!wanted || keyboardOwned) {
        return;
    }

    auto& keyboard = client->getKeyboardManager();
    if (!keyboard.tryClaimKeyboardOwnership()) {
        static bool loggedClaimFailure = false;
        if (!loggedClaimFailure) {
            loggedClaimFailure = true;
            log().debug("bul: keyboard ownership is not available yet");
        }
        return;
    }
    Rect bounds = target->bounds();
    if (messageBox && target == messageBox.get()) {
        Rect const input = messageBox->inputRect();
        if (input.width > 0.f && input.height > 0.f) {
            bounds = input;
        }
    }
    bool const enabled =
        keyboard.tryEnableKeyboard(std::string{}, 128, true, false, false, ::Vec2{bounds.x, bounds.y}, bounds.height);
    if (!enabled) {
        keyboard.releaseKeyboardOwnership();
        log().debug("bul: the engine refused to enable the text keyboard");
        return;
    }
    keyboardOwned = true;
    log().debug("bul: text keyboard claimed at ({:.0f}, {:.0f})", bounds.x, bounds.y);
}

void installInput() {
    static ll::event::ListenerPtr keyListener;
    static ll::event::ListenerPtr mouseListener;
    if (keyListener) {
        return;
    }
    auto& bus = ll::event::EventBus::getInstance();

    keyListener = bus.emplaceListener<ll::event::input::KeyInputEvent>([](ll::event::input::KeyInputEvent& event) {
        bool const closing = state != Modality::Closed;
        if (!closing) {
            return;
        }
        event.cancel();
        if (!event.isDown()) {
            return;
        }
        bool boxOpen = false;
        {
            std::lock_guard lock{mutex};
            boxOpen = messageBox != nullptr;
        }
        if (boxOpen) {
            // The message box owns the keyboard: Escape asks it to close, Enter
            // confirms and the other keys edit its input. Tab is swallowed.
            if (event.keyCode() != kTabKey) {
                routeKey(event.keyCode());
            }
            return;
        }
        if (event.keyCode() == kEscapeKey) {
            // Escape closes an open popup first; only then the window.
            if (Widget* overlay = topOverlay()) {
                overlay->dismissOverlay();
                return;
            }
            closeHost();
            return;
        }
        routeKey(event.keyCode());
    });

    mouseListener =
        bus.emplaceListener<ll::event::input::MouseInputEvent>([](ll::event::input::MouseInputEvent& event) {
            if (state == Modality::Closed) {
                return;
            }
            // Swallow buttons, but let moves through: the engine has to process them
            // to keep its pointer state (GuiData::mPointerX/Y) alive, which is what
            // hit testing reads. Cancelling moves froze the pointer at the position
            // it had before the modal opened.
            bool const isMove  = event.actionButtonId() == MouseAction::ActionMove;
            bool const isWheel = event.actionButtonId() == MouseAction::ActionWheel;
            if (!isMove) {
                event.cancel();
            }
            if (!client) {
                return;
            }
            Point const point = pointerInGuiUnits(*client);
            Widget*     hit   = nullptr;
            bool        click = false;
            {
                std::lock_guard lock{mutex};
                if (!root && !messageBox) {
                    return;
                }
                dropStalePointers();
                if (messageBox) {
                    if (isWheel) {
                        return; // the box does not scroll; the wheel is swallowed
                    }
                    hit = messageBox->hitTest(point);
                    if (!hit) {
                        return;
                    }
                } else {
                    // An open popup gets the pointer first and claims the whole
                    // screen, so an outside click closes it instead of reaching the
                    // control behind it.
                    std::vector<Widget*> overlays;
                    root->collectOverlays(overlays);
                    Widget* claimed = nullptr;
                    for (auto it = overlays.rbegin(); it != overlays.rend(); ++it) {
                        if ((claimed = (*it)->overlayHitTest(point)) != nullptr) {
                            break;
                        }
                    }
                    hit = claimed != nullptr ? claimed : root->hitTest(point);
                    if (isWheel) {
                        // The wheel's `data` is a Windows wheel delta: one notch is
                        // +/-120. Turn it into notches (a touchpad sends fractions)
                        // and negate it, so a positive delta scrolls towards the end.
                        // Shift+wheel scrolls sideways (wheelX).
                        constexpr float kWheelDelta = 120.f;
                        float const     delta       = -static_cast<float>(event.buttonData()) / kWheelDelta;
                        bool const      consumed =
                            isDown(VK_SHIFT) ? root->wheelX(point, delta) : root->wheel(point, delta);
                        log().debug(
                            "bul: wheel at ({:.0f}, {:.0f}) data {} delta {:.2f} consumed {}",
                            point.x,
                            point.y,
                            static_cast<int>(event.buttonData()),
                            delta,
                            consumed
                        );
                        return;
                    }
                }
                bool const pressed =
                    event.actionButtonId() == MouseAction::ActionLeft && event.buttonData() == MouseAction::DataDown;
                bool const released =
                    event.actionButtonId() == MouseAction::ActionLeft && event.buttonData() == MouseAction::DataUp;

                // A drag in progress gets the moves; the release ends it. Without a
                // capture, moves only keep the engine's pointer alive.
                if (isMove && captured) {
                    captured->drag(point);
                    return;
                }
                if (released && captured) {
                    captured->release();
                    captured = nullptr;
                    return;
                }
                if (pressed && hit && hit->press(point)) {
                    captured = hit;
                    return;
                }

                click = pressed;
                if (click) {
                    // A click moves keyboard focus to a focusable control and takes
                    // it away from anything else, like a browser form does.
                    if (hit && hit->focusable() && hit->interactive()) {
                        setFocus(hit);
                    } else {
                        setFocus(nullptr);
                    }
                    log().debug(
                        "bul: click at ({:.0f}, {:.0f}) raw ({}, {}) scale {:.2f} hit={} focused={}",
                        point.x,
                        point.y,
                        client->getGuiData()->mPointerX,
                        client->getGuiData()->mPointerY,
                        client->getGuiData()->mInvGuiScale,
                        (hit && hit->interactive()) ? "widget" : "none",
                        focused != nullptr
                    );
                }
            }
            // Outside the lock: a click handler may close the modal, and closeHost()
            // takes the same mutex.
            if (!click || hit == nullptr) {
                return;
            }
            if (hit->wantsFilePicker()) {
                // Blocks this thread until the dialog closes; the dialog runs its
                // own message loop, so its own window stays responsive. The
                // widget only receives the result.
                log().debug("bul: opening the file dialog");
                if (auto const chosen = platform::openFileDialog("Choose file")) {
                    log().debug("bul: file dialog chose '{}'", *chosen);
                    hit->chooseFile(*chosen);
                } else {
                    log().debug("bul: file dialog cancelled");
                }
                return;
            }
            if (hit->interactive()) {
                hit->notifyClick(point);
            }
        });
}

} // namespace bul::detail
