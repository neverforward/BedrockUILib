#include "bul/modal/ModalInternal.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "ll/api/event/EventBus.h"
#include "ll/api/event/render/UIRenderEvent.h"

#include "mc/client/game/ClientInstance.h"
#include "mc/client/gui/GuiData.h"
#include "mc/client/gui/screens/ScreenView.h"
#include "mc/client/gui/screens/UIScene.h"
#include "mc/client/renderer/screen/MinecraftUIRenderContext.h"

#include "bul/gfx/GameCanvas.h"

namespace bul::detail {

namespace {

void drawModal(MinecraftUIRenderContext& context) {
    // A window paints with the theme of the module that opened it, so another
    // module changing its own theme does not recolour this window.
    Theme const     theme   = themeOfModule(windowOwner);
    gfx::GameCanvas canvas{context};
    Rect const      screen = canvas.screen();
    canvas.fill(screen, Rgba{0.f, 0.f, 0.f, 1.f}, theme.scrim);

    // Hover comes from the engine pointer state once per frame: that state only
    // updates while the engine still processes mouse input, so it cannot be read
    // from the event that triggered the frame.
    Point const pointer = pointerInGuiUnits(context.mClient);

    // The message box is laid out first so its hover state is known before the
    // tree paints; it is painted above everything after the tree.
    if (messageBox) {
        messageBox->layout({0.f, 0.f, screen.width, screen.height}, theme, canvas);
    }

    std::vector<Widget*> overlays;
    Rect                 window{};
    float                width  = 0.f;
    float                height = 0.f;
    if (root) {
        // The window is the content size plus its own padding: measuring the tree
        // gives the children only, so shrinking the frame by the padding used to clip
        // the last child (the button) outside it.
        float const padding    = theme.windowPadding;
        float const maxWidth   = std::min(screen.width * 0.7f, 360.f);
        Size const  wanted     = root->measure(std::max(maxWidth - 2.f * padding, 40.f), theme, canvas);
        width                  = std::min(wanted.width + 2.f * padding, maxWidth);
        height                 = std::min(wanted.height + 2.f * padding, screen.height * 0.85f);
        window                 = Rect::fromCenterSize({screen.width / 2.f, screen.height / 2.f}, width, height);
        root->layout(window.inset(padding, padding), theme, canvas);
        // The layout may have swapped a Router's page (destroying the old page);
        // clear pointers into it before hover handling touches them.
        dropStalePointers();
        root->collectOverlays(overlays);
    } else {
        dropStalePointers();
    }

    Widget* hoverTarget = nullptr;
    if (messageBox) {
        hoverTarget = messageBox->hitTest(pointer);
    } else if (root) {
        // An open popup owns the pointer: it is hovered and hit-tested before the
        // tree, so the row under the pointer highlights and the control behind it
        // cannot react.
        for (auto it = overlays.rbegin(); it != overlays.rend(); ++it) {
            if (Widget* const claimed = (*it)->overlayHitTest(pointer)) {
                hoverTarget = claimed;
                break;
            }
        }
        if (hoverTarget == nullptr) {
            Widget* const hit = root->hitTest(pointer);
            hoverTarget       = (hit != nullptr && hit->interactive()) ? hit : nullptr;
        }
    }
    if (hovered && hovered != hoverTarget) {
        hovered->notifyHover(false);
    }
    hovered = hoverTarget;
    if (hovered) {
        hovered->notifyHover(true);
        hovered->setPointer(pointer);
    }

    if (root) {
        canvas.fill(window, theme.panel, 1.f);
        canvas.outline(window, theme.panelBorder, 1.f);
        root->paint(canvas, theme);
        if (!overlays.empty()) {
            // Flush the tree first: the popup must cover the text drawn under it,
            // and one batch draws all fills before all text.
            canvas.flush();
            for (Widget* const overlayWidget : overlays) {
                overlayWidget->paintOverlay(canvas, theme);
            }
        }

        if (!loggedWindow) {
            loggedWindow = true;
            log().debug(
                "bul: window {:.0f}x{:.0f} of screen {:.0f}x{:.0f} at ({:.0f}, {:.0f})",
                width,
                height,
                screen.width,
                screen.height,
                window.x,
                window.y
            );
            auto const sizes = context.mClient.getGuiData()->mScreenSizeData;
            log().debug(
                "bul: sizes total=({:.0f},{:.0f}) client=({:.0f},{:.0f}) ui=({:.0f},{:.0f}) scale={:.3f}",
                sizes->totalScreenSize->x,
                sizes->totalScreenSize->y,
                sizes->clientScreenSize->x,
                sizes->clientScreenSize->y,
                sizes->clientUIScreenSize->x,
                sizes->clientUIScreenSize->y,
                context.mClient.getGuiData()->mGuiScale
            );
        }
    }

    if (messageBox) {
        canvas.flush();
        messageBox->paint(canvas, theme);
    }
    canvas.flush();
}

} // namespace

void renderModalFrame(MinecraftUIRenderContext& context) {
    std::vector<EditAction> edits;
    {
        std::lock_guard lock{mutex};
        if (!visible || (!root && !messageBox)) {
            return;
        }
        // The stack may still reference the scene we just popped: release our copy a
        // few frames later instead of immediately.
        if (retiredScene && ++retiredFrames > 10) {
            retiredScene.reset();
            retiredFrames = 0;
        }
        edits.swap(pendingEdits);
    }

    // Applied here, on the thread that paints, so an edit that reallocates the
    // value string can never run while the tree is being drawn. The callbacks
    // run outside the lock: one of them may close the window.
    for (auto& edit : edits) {
        edit();
    }
    // A message box action (button, mask click, Escape) is handled the same way:
    // before drawing, outside the lock, because its callback may open another box.
    processMessageBox();

    std::lock_guard lock{mutex};
    if (!visible || (!root && !messageBox)) {
        return;
    }
    // A page swap in a Router destroys the previous page, so focus, capture and
    // hover may point into it; clear them before anything reads them.
    dropStalePointers();
    // The platform keyboard follows the focused text field; without it the
    // engine sends no typed text at all.
    syncTextKeyboard();
    drawModal(context);
}

void installRender() {
    static ll::event::ListenerPtr listener;
    if (listener) {
        return;
    }
    auto& bus = ll::event::EventBus::getInstance();
    listener  = bus.emplaceListener<ll::event::BeforeUIRenderEvent>([](ll::event::BeforeUIRenderEvent& event) {
        tryApplyClose();
        if (&event.screenView() != ourView()) {
            return; // only our placeholder's pass is replaced
        }
        event.cancel();
        renderModalFrame(event.uiRenderContext());
    });
}

} // namespace bul::detail
