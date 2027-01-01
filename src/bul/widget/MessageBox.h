#pragma once

#include <atomic>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "bul/Color.h"
#include "bul/widget/Widget.h"

namespace bul {

/// What closed a message box.
enum class MessageBoxAction { Confirm, Cancel, Close };

/// The icon shown beside the message.
enum class MessageBoxType { None, Success, Info, Warning, Error };

/// The contents and behaviour of one message box. `alert` / `confirm` / `prompt`
/// fill in the defaults for those three shapes; `showMessageBox` takes the
/// options as given.
struct BUL_API MessageBoxOptions {
    /// Title line at the top (empty hides the row's text).
    std::string title{};
    /// Message text; wrapped to the dialog width, newlines start a new line.
    std::string    message{};
    MessageBoxType type{MessageBoxType::None};
    /// The close button in the top-right corner.
    bool        showClose{true};
    bool        showCancelButton{false};
    bool        showConfirmButton{true};
    std::string cancelButtonText{"Cancel"};
    std::string confirmButtonText{"OK"};
    /// When false (the default) a dismiss (close button, mask click, Escape) is
    /// reported as `Cancel` while a cancel button is shown, and as `Close`
    /// otherwise. When true it is always `Close`.
    bool distinguishCancelAndClose{false};
    bool closeOnClickModal{true};
    bool closeOnPressEscape{true};
    /// Shows a text field (the prompt shape).
    bool        showInput{false};
    std::string inputPlaceholder{};
    std::string inputValue{};
    std::string inputErrorMessage{"Input is invalid!"};
    /// Returns true when the input is valid; false shows `inputErrorMessage` and
    /// blocks Confirm. Should be a pure function.
    std::function<bool(std::string const&)> inputValidator{};
    /// Centres title, message and buttons instead of aligning them left / right.
    bool center{false};
    /// Runs when the box closes (Confirm, Cancel or Close); receives the input
    /// value (empty when there is no input).
    std::function<void(MessageBoxAction, std::string const&)> callback{};
    /// Runs before the box closes; returning false keeps it open. Receives the
    /// same arguments as `callback`.
    std::function<bool(MessageBoxAction, std::string const&)> beforeClose{};
};

/// The dialog layer of a message box: paints the screen scrim and the centred
/// dialog, and turns presses and keys into a `MessageBoxAction` for the host to
/// process. It is not part of a window's tree; the modal host owns it and paints
/// it above everything else.
class BUL_API MessageBox : public Widget {
public:
    explicit MessageBox(MessageBoxOptions options);

    static constexpr std::string_view kTypeName{"MessageBox"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    [[nodiscard]] MessageBoxOptions const& options() const noexcept { return mOptions; }
    [[nodiscard]] std::string const&       inputValue() const noexcept { return mInput; }
    [[nodiscard]] bool                     inputInvalid() const noexcept { return mInvalid; }
    /// Where the input field sits, for placing the platform keyboard; empty when
    /// there is no input field.
    [[nodiscard]] Rect inputRect() const noexcept { return mInputRect; }
    /// The dialog rectangle, for tests and scripts.
    [[nodiscard]] Rect dialogRect() const noexcept { return mDialog; }
    [[nodiscard]] Rect confirmRect() const noexcept { return mConfirmRect; }
    [[nodiscard]] Rect cancelRect() const noexcept { return mCancelRect; }
    [[nodiscard]] Rect closeRect() const noexcept { return mCloseRect; }

    /// Records an action; the host drains it outside its own lock. Only the
    /// first pending action is kept.
    void               requestAction(MessageBoxAction action) noexcept;
    [[nodiscard]] bool takeAction(MessageBoxAction& action) noexcept;

    [[nodiscard]] Size measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void               layout(Rect const& outer, Theme const&, Canvas const&) override;
    void               paintContent(Canvas&, Theme const&) const override;
    void               setHovered(bool hovered) override { mHovered = hovered; }
    void               setPointer(Point point) override { mPointer = point; }
    [[nodiscard]] bool focusable() const noexcept override { return true; }
    [[nodiscard]] bool interactive() const noexcept override { return true; }
    [[nodiscard]] bool acceptsTextInput() const noexcept override { return mEditing; }
    void               textInput(std::string_view text) override;
    bool               key(KeyStroke const& stroke) override;
    [[nodiscard]] bool press(Point point) override;
    void               drag(Point) override {}
    void               release() override {}
    void               setControlState(ControlState const& state) override { mState = state; }

private:
    void                           relayout(Theme const& theme, Canvas const& canvas);
    void                           updateValidation();
    void                           insertText(std::string_view text);
    void                           deleteAtCursor(int direction);
    void                           moveCursor(int direction);
    [[nodiscard]] bool             confirm() noexcept;
    [[nodiscard]] MessageBoxAction dismissAction() const noexcept;

    MessageBoxOptions        mOptions{};
    std::string              mInput{};
    bool                     mEditing{};
    bool                     mValidationAttempted{};
    bool                     mInvalid{};
    std::size_t              mCursor{};
    Point                    mPointer{};
    bool                     mHovered{};
    ControlState             mState{};
    Rect                     mDialog{};
    Rect                     mCloseRect{};
    Rect                     mIconRect{};
    Rect                     mInputRect{};
    Rect                     mCancelRect{};
    Rect                     mConfirmRect{};
    std::vector<std::string> mMessageLines{};
    float                    mTitleScale{};
    float                    mTitleWidth{};
    float                    mLineHeight{};
    float                    mMessageStartY{};
    float                    mMessageTextX{};
    float                    mMessageTextWidth{};
    float                    mInputErrorY{};
    bool                     mHasMessage{};
    bool                     mHasButtons{};
    std::atomic<int>         mPending{0};
};

} // namespace bul
