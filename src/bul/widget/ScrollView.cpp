#include "bul/Spec.h"

#include "bul/widget/ScrollView.h"

#include <algorithm>
#include <utility>

#include "bul/Theme.h"

namespace bul {

namespace {

constexpr float kBarWidth = 2.f;
/// Gap between the content and the bar lane.
constexpr float kBarPadding = 4.f;
constexpr float kLane       = kBarWidth + kBarPadding;
constexpr float kThumbMin   = 12.f;

} // namespace

ScrollView& ScrollView::content(std::unique_ptr<Widget> child) {
    if (child) {
        child->setParent(this);
    }
    mContent = std::move(child);
    return *this;
}

float ScrollView::contentAreaWidth() const noexcept {
    return std::max(mBounds.width - (mShowVerticalBar ? kLane : 0.f), 0.f);
}

float ScrollView::contentAreaHeight() const noexcept {
    return std::max(mBounds.height - (mShowHorizontalBar ? kLane : 0.f), 0.f);
}

ScrollView& ScrollView::scrollTo(float value) {
    // Before the first layout there is no content size to clamp against, so the
    // request is kept and clamped when the content is laid out.
    mOffset = mContentHeight > 0.f ? layout::clampScroll(value, {mContentHeight, contentAreaHeight()})
                                   : std::max(value, 0.f);
    return *this;
}

ScrollView& ScrollView::scrollBy(float delta) { return scrollTo(mOffset + delta); }

ScrollView& ScrollView::scrollToX(float value) {
    mOffsetX =
        mContentWidth > 0.f ? layout::clampScroll(value, {mContentWidth, contentAreaWidth()}) : std::max(value, 0.f);
    return *this;
}

ScrollView& ScrollView::scrollByX(float delta) { return scrollToX(mOffsetX + delta); }

Size ScrollView::measureContent(float availableWidth, Theme const& theme, Canvas const& canvas) const {
    if (!mContent) {
        return {mMargin.horizontal(), mMargin.vertical()};
    }
    Size const size   = mContent->measure(availableWidth, theme, canvas);
    float      height = size.height;
    if (mViewport > 0.f) {
        height = std::min(height, mViewport);
    }
    return {size.width + mMargin.horizontal(), height + mMargin.vertical()};
}

void ScrollView::layout(Rect const& outer, Theme const& theme, Canvas const& canvas) {
    Theme const resolved = resolvedTheme(theme);
    mBounds              = contentRect(outer);
    if (!mContent) {
        return;
    }

    // A bar takes room from the content, and content that then becomes narrower
    // or shorter may need the other bar too; repeat until the bars settle.
    float availWidth  = mBounds.width;
    float availHeight = mBounds.height;
    bool  showVertical{};
    bool  showHorizontal{};
    Size  contentSize{};
    for (int pass = 0; pass < 3; ++pass) {
        contentSize    = mContent->measure(availWidth, resolved, canvas);
        showVertical   = mScrollbar && contentSize.height > availHeight;
        showHorizontal = mScrollbar && contentSize.width > availWidth;
        float const nextWidth  = std::max(mBounds.width - (showVertical ? kLane : 0.f), 0.f);
        float const nextHeight = std::max(mBounds.height - (showHorizontal ? kLane : 0.f), 0.f);
        if (nextWidth == availWidth && nextHeight == availHeight) {
            break;
        }
        availWidth  = nextWidth;
        availHeight = nextHeight;
    }
    mContentWidth      = contentSize.width;
    mContentHeight     = contentSize.height;
    mShowVerticalBar   = showVertical;
    mShowHorizontalBar = showHorizontal;

    mOffset  = layout::clampScroll(mOffset, {mContentHeight, contentAreaHeight()});
    mOffsetX = layout::clampScroll(mOffsetX, {mContentWidth, contentAreaWidth()});

    // Taller content keeps the viewport width (so a column can stretch); wider
    // content keeps its own width so the horizontal offset can reveal the rest.
    float const layoutWidth = std::max(contentAreaWidth(), mContentWidth);
    mContent->layout({mBounds.x - mOffsetX, mBounds.y - mOffset, layoutWidth, mContentHeight}, resolved, canvas);
}

Rect ScrollView::barRect() const noexcept {
    return {mBounds.right() - kBarWidth, mBounds.y, kBarWidth, contentAreaHeight()};
}

layout::Thumb ScrollView::barThumb() const noexcept {
    return layout::scrollThumb({mContentHeight, contentAreaHeight()}, mOffset, contentAreaHeight(), kThumbMin);
}

Rect ScrollView::horizontalBarRect() const noexcept {
    return {mBounds.x, mBounds.bottom() - kBarWidth, contentAreaWidth(), kBarWidth};
}

layout::Thumb ScrollView::horizontalBarThumb() const noexcept {
    return layout::scrollThumb({mContentWidth, contentAreaWidth()}, mOffsetX, contentAreaWidth(), kThumbMin);
}

void ScrollView::paintContent(Canvas& canvas, Theme const& theme) const {
    if (!mContent) {
        return;
    }

    // Only the part inside the viewport is drawn: the content itself is laid out
    // larger than the viewport and shifted by the offsets.
    // Flush what earlier siblings recorded before narrowing the clip: the engine's
    // text batch is drawn at flush time with the *current* clip, so pending text
    // from above the viewport would otherwise be cut away by it.
    canvas.flush();
    canvas.pushClip(mBounds);
    mContent->paint(canvas, theme);
    // The engine draws text in a deferred batch, so it has to be submitted while
    // the clip is still active; otherwise the edge rows would paint over the
    // viewport after popClip.
    canvas.flush();
    canvas.popClip();

    if (!mScrollbar) {
        return;
    }
    if (scrollable()) {
        Rect const          track = barRect();
        layout::Thumb const thumb = barThumb();
        canvas.fill(track, theme.button.withAlpha(0.4f), 1.f);
        canvas.fill({track.x, track.y + thumb.start, kBarWidth, thumb.length}, theme.textMuted, 1.f);
    }
    if (scrollableX()) {
        Rect const          track = horizontalBarRect();
        layout::Thumb const thumb = horizontalBarThumb();
        canvas.fill(track, theme.button.withAlpha(0.4f), 1.f);
        canvas.fill({track.x + thumb.start, track.y, thumb.length, kBarWidth}, theme.textMuted, 1.f);
    }
}

Widget* ScrollView::hitTest(Point point) {
    if (!displayed()) {
        return nullptr;
    }
    if (!mBounds.contains(point)) {
        return nullptr;
    }
    // A bar claims the pointer before the content, so a press on the bar starts a
    // drag instead of reaching a control underneath.
    if (mScrollbar) {
        if (scrollable() && point.x >= mBounds.right() - kBarWidth && point.y <= mBounds.y + contentAreaHeight()) {
            return this;
        }
        if (scrollableX() && point.y >= mBounds.bottom() - kBarWidth) {
            return this;
        }
    }
    if (mContent) {
        if (Widget* hit = mContent->hitTest(point)) {
            return hit;
        }
    }
    return this;
}

bool ScrollView::wheel(Point point, float delta) {
    if (!mBounds.contains(point)) {
        return false;
    }
    if (mContent && mContent->wheel(point, delta)) {
        return true;
    }
    if (scrollable()) {
        scrollBy(delta * mWheelStep);
        return true;
    }
    // A view that only scrolls sideways still answers the plain wheel.
    if (scrollableX()) {
        scrollByX(delta * mWheelStep);
        return true;
    }
    return false;
}

bool ScrollView::wheelX(Point point, float delta) {
    if (!mBounds.contains(point)) {
        return false;
    }
    if (mContent && mContent->wheelX(point, delta)) {
        return true;
    }
    if (!scrollableX()) {
        return false;
    }
    scrollByX(delta * mWheelStep);
    return true;
}

bool ScrollView::press(Point point) {
    if (!mScrollbar || !mBounds.contains(point)) {
        return false;
    }
    if (scrollable() && point.x >= mBounds.right() - kBarWidth && point.y <= mBounds.y + contentAreaHeight()) {
        Rect const          track = barRect();
        layout::Thumb const thumb = barThumb();
        Rect const          thumbRect{track.x, track.y + thumb.start, kBarWidth, thumb.length};
        mDragGrab       = thumbRect.contains(point) ? point.y - thumbRect.y : thumb.length * 0.5f;
        mDragging       = true;
        mDragHorizontal = false;
        applyDrag(point);
        return true;
    }
    if (scrollableX() && point.y >= mBounds.bottom() - kBarWidth) {
        Rect const          track = horizontalBarRect();
        layout::Thumb const thumb = horizontalBarThumb();
        Rect const          thumbRect{track.x + thumb.start, track.y, thumb.length, kBarWidth};
        mDragGrabX      = thumbRect.contains(point) ? point.x - thumbRect.x : thumb.length * 0.5f;
        mDragging       = true;
        mDragHorizontal = true;
        applyDragX(point);
        return true;
    }
    return false;
}

void ScrollView::drag(Point point) {
    if (!mDragging) {
        return;
    }
    if (mDragHorizontal) {
        applyDragX(point);
    } else {
        applyDrag(point);
    }
}

void ScrollView::release() { mDragging = false; }

void ScrollView::applyDrag(Point point) {
    float const area   = contentAreaHeight();
    float const travel = area - barThumb().length;
    if (travel <= 0.f) {
        return;
    }
    float const start = std::clamp(point.y - mBounds.y - mDragGrab, 0.f, travel);
    float const max   = std::max(mContentHeight - area, 0.f);
    mOffset           = max * (start / travel);
}

void ScrollView::applyDragX(Point point) {
    float const area   = contentAreaWidth();
    float const travel = area - horizontalBarThumb().length;
    if (travel <= 0.f) {
        return;
    }
    float const start = std::clamp(point.x - mBounds.x - mDragGrabX, 0.f, travel);
    float const max   = std::max(mContentWidth - area, 0.f);
    mOffsetX          = max * (start / travel);
}

void ScrollView::setControlState(ControlState const& state) {
    if (mContent) {
        mContent->setControlState(state);
    }
}

void ScrollView::collectFocusables(std::vector<Widget*>& out) {
    if (!displayed()) {
        return;
    }
    if (mContent) {
        mContent->collectFocusables(out);
    }
}

void ScrollView::collectOverlays(std::vector<Widget*>& out) {
    if (mContent) {
        mContent->collectOverlays(out);
    }
}

ScrollView& ScrollView::apply(spec::ScrollView const& node) {
    viewport(node.viewport);
    scrollbar(node.scrollbar);
    wheelStep(node.wheelStep);
    if (node.content) {
        if (auto built = node.content->build()) {
            content(std::move(built));
        }
    }
    return *this;
}

std::vector<Widget*> ScrollView::children() const {
    std::vector<Widget*> out;
    if (mContent) {
        out.push_back(mContent.get());
    }
    return out;
}

} // namespace bul
