#pragma once

#include <memory>
#include <string_view>
#include <vector>

#include "bul/Layout.h"
#include "bul/widget/Widget.h"

namespace bul::spec {
struct ScrollView;
}

namespace bul {

/// A viewport over a taller or wider content widget: the content is laid out at
/// its measured size, shifted by `offset` / `offsetX`, clipped to the viewport,
/// and a scroll bar shows on each axis whose content does not fit. Both bars
/// appear automatically when the content overflows that axis.
///
/// Scrolling is by wheel (Shift+wheel on the horizontal axis), by dragging the
/// bar, or by `scrollTo` / `scrollToX`; `scrollBy` / `scrollByX` are their
/// relative forms.
class BUL_API ScrollView : public Widget {
public:
    static constexpr std::string_view kTypeName{"ScrollView"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    [[nodiscard]] std::vector<Widget*> children() const override;

    /// Applies a spec node; the spec layer calls this so the mapping lives here.
    ScrollView& apply(spec::ScrollView const& node);

    /// The single content, usually a `Stack`.
    ScrollView& content(std::unique_ptr<Widget> child);
    /// Height of the viewport; 0 (the default) means "as tall as the content" --
    /// a scroll view without a limit simply does not scroll.
    ScrollView& viewport(float value) noexcept {
        mViewport = value;
        return *this;
    }
    /// Draws the bar on the right edge; on by default.
    ScrollView& scrollbar(bool value) noexcept {
        mScrollbar = value;
        return *this;
    }
    [[nodiscard]] bool  scrollbar() const noexcept { return mScrollbar; }
    [[nodiscard]] float viewport() const noexcept { return mViewport; }

    /// Distance the wheel scrolls per notch (one notch of the wheel).
    ScrollView& wheelStep(float value) noexcept {
        mWheelStep = value;
        return *this;
    }

    ScrollView& scrollTo(float value);
    ScrollView& scrollBy(float delta);
    ScrollView& scrollToX(float value);
    ScrollView& scrollByX(float delta);

    [[nodiscard]] float offset() const noexcept { return mOffset; }
    [[nodiscard]] float offsetX() const noexcept { return mOffsetX; }
    [[nodiscard]] float contentHeight() const noexcept { return mContentHeight; }
    [[nodiscard]] float contentWidth() const noexcept { return mContentWidth; }
    [[nodiscard]] bool  scrollable() const noexcept { return mContentHeight > contentAreaHeight(); }
    [[nodiscard]] bool  scrollableX() const noexcept { return mContentWidth > contentAreaWidth(); }

    [[nodiscard]] Size    measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void                  layout(Rect const& outer, Theme const&, Canvas const&) override;
    void                  paintContent(Canvas&, Theme const&) const override;
    [[nodiscard]] Widget* hitTest(Point point) override;
    [[nodiscard]] bool    wheel(Point point, float delta) override;
    [[nodiscard]] bool    wheelX(Point point, float delta) override;
    [[nodiscard]] bool    press(Point point) override;
    void                  drag(Point point) override;
    void                  release() override;
    void                  setControlState(ControlState const& state) override;
    void                  collectFocusables(std::vector<Widget*>& out) override;
    void                  collectOverlays(std::vector<Widget*>& out) override;

private:
    /// Room the bar lane takes from the content on each axis.
    [[nodiscard]] float contentAreaWidth() const noexcept;
    [[nodiscard]] float contentAreaHeight() const noexcept;
    /// The vertical bar lane.
    [[nodiscard]] Rect          barRect() const noexcept;
    [[nodiscard]] layout::Thumb barThumb() const noexcept;
    /// The horizontal bar lane.
    [[nodiscard]] Rect          horizontalBarRect() const noexcept;
    [[nodiscard]] layout::Thumb horizontalBarThumb() const noexcept;
    /// Maps the pointer to an offset while a bar is dragged.
    void applyDrag(Point point);
    void applyDragX(Point point);

    std::unique_ptr<Widget> mContent;
    float                   mViewport{};
    float                   mOffset{};
    float                   mOffsetX{};
    mutable float           mContentHeight{};
    mutable float           mContentWidth{};
    mutable bool            mShowVerticalBar{};
    mutable bool            mShowHorizontalBar{};
    bool                    mScrollbar{true};
    float                   mWheelStep{24.f};
    bool                    mDragging{};
    bool                    mDragHorizontal{};
    float                   mDragGrab{};
    float                   mDragGrabX{};
};

} // namespace bul
