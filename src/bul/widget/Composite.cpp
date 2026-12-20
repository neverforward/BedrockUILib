#include "bul/widget/Composite.h"

#include <utility>

namespace bul {

Composite::Composite(std::unique_ptr<Widget> content) { this->content(std::move(content)); }

Composite& Composite::content(std::unique_ptr<Widget> child) {
    if (child) {
        child->setParent(this);
    }
    mContent = std::move(child);
    return *this;
}

std::vector<Widget*> Composite::children() const {
    if (mContent) {
        return {mContent.get()};
    }
    return {};
}

Size Composite::measureContent(float availableWidth, Theme const& theme, Canvas const& canvas) const {
    if (!mContent) {
        return {};
    }
    return mContent->measure(availableWidth, theme, canvas);
}

void Composite::layout(Rect const& outer, Theme const& theme, Canvas const& canvas) {
    Widget::layout(outer, theme, canvas);
    if (mContent) {
        mContent->layout(mBounds, theme, canvas);
    }
}

void Composite::paintContent(Canvas& canvas, Theme const& theme) const {
    if (mContent) {
        mContent->paint(canvas, theme);
    }
}

Widget* Composite::hitTest(Point point) {
    if (!displayed()) {
        return nullptr;
    }
    if (mContent) {
        if (Widget* hit = mContent->hitTest(point)) {
            return hit;
        }
    }
    return mBounds.contains(point) ? this : nullptr;
}

void Composite::setControlState(ControlState const& state) {
    if (mContent) {
        mContent->setControlState(state);
    }
}

void Composite::collectFocusables(std::vector<Widget*>& out) {
    if (!displayed()) {
        return;
    }
    if (mContent) {
        mContent->collectFocusables(out);
    }
}

void Composite::collectOverlays(std::vector<Widget*>& out) {
    if (mContent) {
        mContent->collectOverlays(out);
    }
}

bool Composite::wheel(Point point, float delta) {
    if (!displayed() || !mBounds.contains(point)) {
        return false;
    }
    return mContent ? mContent->wheel(point, delta) : false;
}

bool Composite::wheelX(Point point, float delta) {
    if (!displayed() || !mBounds.contains(point)) {
        return false;
    }
    return mContent ? mContent->wheelX(point, delta) : false;
}

} // namespace bul
