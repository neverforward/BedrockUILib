#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "bul/Color.h"
#include "bul/widget/Composite.h"
#include "bul/widget/Widget.h"

namespace bul {

/// A tooltip: wraps one trigger widget, shows a small text bubble next to it on
/// hover (or on demand), and forwards pointer, keyboard and text input to the
/// wrapped control so wrapping a control does not change how it works.
///
/// The bubble is an overlay: it is painted above the window and, when
/// `enterable` is on, claims the pointer over the bubble so the pointer can
/// move from the trigger into the bubble without the tooltip closing.
class BUL_API Tooltip : public Composite {
public:
    enum class Effect { Dark, Light };
    enum class Placement {
        Top,
        TopStart,
        TopEnd,
        Bottom,
        BottomStart,
        BottomEnd,
        Left,
        LeftStart,
        LeftEnd,
        Right,
        RightStart,
        RightEnd,
    };

    explicit Tooltip(std::unique_ptr<Widget> trigger = nullptr);
    Tooltip(std::string text, std::unique_ptr<Widget> trigger = nullptr);

    static constexpr std::string_view kTypeName{"Tooltip"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    /// The bubble text (may contain '\n'); wrapped to the bubble's maximum width.
    Tooltip&                         content(std::string text);
    [[nodiscard]] std::string const& contentText() const noexcept { return mText; }

    Tooltip&             effect(Effect value) noexcept;
    [[nodiscard]] Effect effect() const noexcept { return mEffect; }

    Tooltip&                placement(Placement value) noexcept;
    [[nodiscard]] Placement placement() const noexcept { return mPlacement; }

    /// A disabled tooltip never shows, by hover or by `visible(true)`.
    Tooltip&           disabled(bool value) noexcept;
    [[nodiscard]] bool disabled() const noexcept { return mDisabled; }

    /// Extra distance between the trigger and the bubble.
    Tooltip&            offset(float value) noexcept;
    [[nodiscard]] float offset() const noexcept { return mOffset; }

    Tooltip&           showArrow(bool value) noexcept;
    [[nodiscard]] bool showArrow() const noexcept { return mShowArrow; }

    /// Seconds to wait after hover before the bubble appears (0 = immediately).
    Tooltip&            openDelay(float seconds) noexcept;
    [[nodiscard]] float openDelay() const noexcept { return mOpenDelay; }

    /// Seconds the bubble stays after appearing before hiding by itself
    /// (0 = never). The bubble does not reopen until the pointer leaves and
    /// enters the trigger again.
    Tooltip&            hideAfter(float seconds) noexcept;
    [[nodiscard]] float hideAfter() const noexcept { return mHideAfter; }

    /// Whether the pointer may move into the bubble to keep the tooltip open.
    Tooltip&           enterable(bool value) noexcept;
    [[nodiscard]] bool enterable() const noexcept { return mEnterable; }

    /// Manual mode: hover does not show or hide the bubble; use `visible`.
    Tooltip&           manual(bool value) noexcept;
    [[nodiscard]] bool manual() const noexcept { return mManual; }

    /// Shows or hides the bubble programmatically (`value` / `v-model`).
    Tooltip&           visible(bool value);
    [[nodiscard]] bool visible() const noexcept { return mVisible; }
    Tooltip&           show();
    Tooltip&           hide();

    /// Geometry of the bubble and its arrow after the last layout.
    [[nodiscard]] Rect bubbleRect() const noexcept { return mBubble; }
    [[nodiscard]] Rect arrowRect() const noexcept { return mArrow; }

    [[nodiscard]] Widget* hitTest(Point point) override;
    void                  layout(Rect const& outer, Theme const&, Canvas const&) override;
    void                  paintOverlayContent(Canvas&, Theme const&) const override;
    void                  collectOverlays(std::vector<Widget*>& out) override;
    [[nodiscard]] Widget* overlayHitTest(Point point) override;
    void                  dismissOverlay() override;
    void                  setHovered(bool hovered) override;
    void                  setPointer(Point point) override;
    [[nodiscard]] bool    press(Point point) override;
    void                  drag(Point point) override;
    void                  release() override;
    void                  activate() override;
    void                  activateAt(Point point) override;
    [[nodiscard]] bool    focusable() const noexcept override;
    void                  setFocused(bool focused) override;
    [[nodiscard]] bool    acceptsTextInput() const noexcept override;
    void                  textInput(std::string_view text) override;
    bool                  key(KeyStroke const& stroke) override;
    [[nodiscard]] bool    interactive() const noexcept override;

private:
    enum class ArrowDirection { Down, Up, Left, Right };

    void                         showNow();
    void                         hideNow() noexcept;
    void                         updateBubble(Theme const& theme, Canvas const& canvas);
    [[nodiscard]] ArrowDirection arrowDirection() const noexcept;

    std::string                           mText{};
    Effect                                mEffect{Effect::Dark};
    Placement                             mPlacement{Placement::Bottom};
    bool                                  mDisabled{};
    float                                 mOffset{};
    bool                                  mShowArrow{true};
    float                                 mOpenDelay{};
    float                                 mHideAfter{};
    bool                                  mEnterable{true};
    bool                                  mManual{};
    bool                                  mVisible{};
    bool                                  mHovered{};
    bool                                  mChildHovered{};
    bool                                  mOpenPending{};
    bool                                  mSuppressed{};
    std::chrono::steady_clock::time_point mOpenDeadline{};
    std::chrono::steady_clock::time_point mShownAt{};
    Point                                 mPointer{};
    Rect                                  mBubble{};
    Rect                                  mArrow{};
    std::vector<std::string>              mTextLines{};
    float                                 mLineHeight{};
};

} // namespace bul
