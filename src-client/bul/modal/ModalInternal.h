#pragma once

// Shared state and entry points of the modal host. Split by responsibility:
//   ModalState.cpp  - state, logging, small helpers
//   ModalHost.cpp   - placeholder scene lifecycle, engine hooks, queue-aware close
//   ModalRender.cpp - drawing the widget tree in place of the placeholder pass
//   ModalInput.cpp  - key/mouse capture and routing into the tree
//   ModalText.cpp   - text character routing (the engine's own text entry point)
//   Modal.cpp       - public API (showModal/closeModal/...), nothing else

#include <functional>
#include <memory>
#include <mutex>
#include <vector>

#include "bul/Theme.h"
#include "bul/Widget.h"
#include "bul/widget/MessageBox.h"

#include "ll/api/io/Logger.h"
#include "ll/api/service/TargetedBedrock.h"

#include "mc/client/gui/screens/interfaces/ISceneStack.h"

class IClientInstance;
class AbstractScene;
class ScreenView;
class MinecraftUIRenderContext;

namespace bul::detail {

/// Closed -> Open -> Closing -> (exit hook) Closed. Single flight: a second close
/// must not schedule a second pop, or the screen underneath is taken down too.
enum class Modality { Closed, Open, Closing };

extern std::mutex                       mutex;
extern std::unique_ptr<Widget>          root;
extern std::shared_ptr<::AbstractScene> scene;
extern std::shared_ptr<::AbstractScene> retiredScene;
extern ::IClientInstance*               client;
extern bool                             visible;
extern Modality                         state;
extern bool                             popIssued;
extern int                              popRetries;
extern int                              closingFrames;
extern bool                             leaveAsked;
extern int                              retiredFrames;
extern bool                             loggedWindow;
extern bool                             loggedPushResult;
/// The module (HMODULE as an opaque pointer) that opened the current window; the
/// window paints with that module's theme. Null when no window is open.
extern void* windowOwner;
extern Widget*                          hovered;
/// Widget that captured the pointer (a drag in progress), or nullptr.
extern Widget* captured;
/// Widget that owns the keyboard, or nullptr. Guarded by `mutex`.
extern Widget* focused;

/// The message box layer, painted above the window and claiming all input while
/// open, or nullptr. Guarded by `mutex`. It is not part of the window's tree.
extern std::unique_ptr<MessageBox> messageBox;
/// The widget that had focus when the message box opened; focus is restored to it
/// (when it is still in the tree) after the box closes.
extern Widget* messageBoxFocus;

/// Opens the host with `windowRoot` (which may be null when only a message box
/// is shown) for `owner`'s theme. Used by `showModal` and `showMessageBox`.
bool openWindow(std::unique_ptr<Widget> windowRoot, void* owner);

/// Drains a pending message box action: runs its `beforeClose`, closes the layer
/// and restores focus, then runs `callback` outside the lock. Called by the
/// render thread before drawing.
void processMessageBox();

/// Whether this host currently owns the platform keyboard. Guarded by `mutex`.
/// The engine only delivers typed text (and drives the IME) to a screen that
/// claimed the keyboard through `KeyboardManager`, so this is what actually
/// makes an input editable.
extern bool keyboardOwned;

/// The ScreenView of the pass currently rendering our placeholder, set by the
/// `UIScene::$render` hook. Thread-local because UI rendering is per thread.
[[nodiscard]] ::ScreenView*& ourView();

/// The module that contains `address`, or nullptr. Used to attribute a theme to
/// the module that called `setTheme` / `showModal`.
[[nodiscard]] void* moduleOfAddress(void const* address);

/// The theme stored for a module, or `Theme::neutral()` when it never set one.
/// Every module has its own theme, so one mod's `setTheme` cannot recolour
/// another mod's window. The caller must hold `mutex`.
[[nodiscard]] Theme themeOfModule(void* module);

/// Stores `theme` for a module. The caller must hold `mutex`.
void setThemeOfModule(void* module, Theme theme);

/// Whether `node` is still part of the open window's widget tree. A page swap in
/// a `Router` can destroy widgets the host still holds, so the host checks
/// before touching focus, pointer capture or hover.
[[nodiscard]] bool inTree(Widget const* node);

/// Clears focus, pointer capture and hover when they point into a subtree the
/// tree no longer contains. The caller must hold `mutex`.
void dropStalePointers();

[[nodiscard]] ll::io::Logger&                            log();
[[nodiscard]] Bedrock::NotNullNonOwnerPtr<::ISceneStack> sceneStack(::IClientInstance& client);
[[nodiscard]] bool                                       isOurScene(::AbstractScene const* scene);
[[nodiscard]] Point                                      pointerInGuiUnits(::IClientInstance& client);

/// Moves keyboard focus. The caller must hold `mutex`; the previous owner is
/// told it lost focus before the new one is told it gained it.
void setFocus(Widget* target);

/// Edits produced by the input thread and applied by the render thread before
/// the next paint. Input events and UI rendering can run on different threads,
/// and the edit itself reallocates the value string, so it must never run while
/// the tree is being drawn.
using EditAction = std::function<void()>;

/// Queues an edit (`mutex` is taken here). Dropped when no window is open.
void queueEdit(EditAction action);

/// Edits waiting for the next frame. Guarded by `mutex`; drained by
/// ModalRender.cpp, cleared when the window closes.
extern std::vector<EditAction> pendingEdits;

/// Claims or releases the platform keyboard for the focused text field. Called
/// once per frame under `mutex` while our scene renders, and on close.
void syncTextKeyboard();
void releaseTextKeyboard();

// Host lifecycle (ModalHost.cpp).
void installHostHooks();
bool openHost();
void closeHost();
void finishClose(char const* reason);
void tryApplyClose();

// Rendering (ModalRender.cpp).
void installRender();
void renderModalFrame(MinecraftUIRenderContext& context);

// Input (ModalInput.cpp).
void installInput();

// Text characters (ModalText.cpp). The engine has no event for typed text: the
// only interceptable entry point is the client input callback itself.
void installTextRouting();

} // namespace bul::detail
