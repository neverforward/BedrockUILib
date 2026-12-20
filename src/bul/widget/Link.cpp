#include "bul/widget/Link.h"

#include <algorithm>
#include <utility>

#include "bul/Theme.h"

namespace bul {

namespace {

constexpr float kPadX = 2.f;
constexpr float kPadY = 1.f;

} // namespace

Link::Link(std::string text, std::function<void()> onClick) : mText(std::move(text)) {
    if (onClick) {
        Widget::onClick(std::move(onClick));
    }
}

Size Link::measureContent(float, Theme const& theme, Canvas const& canvas) const {
    float const scale = theme.fontScale * mScale;
    return {
        canvas.textWidth(mText, scale) + 2.f * kPadX + mMargin.horizontal(),
        canvas.lineHeight(scale) + 2.f * kPadY + mMargin.vertical()
    };
}

void Link::paintContent(Canvas& canvas, Theme const& theme) const {
    float const scale = theme.fontScale * mScale;

    // The style layer can give the link a surface or a border; by default it is
    // text only.
    if (theme.background) {
        Widget::paintBox(
            canvas,
            mBounds,
            theme.borderRadius,
            *theme.background,
            1.f,
            theme.borderWidth.value_or(0.f)
        );
    }
    if (theme.border) {
        Widget::paintBorder(canvas, mBounds, theme.borderRadius, *theme.border, theme.borderWidth.value_or(1.f), 1.f);
    }

    Rgba const  color = theme.color.value_or(theme.accent);
    float const lineHeight = canvas.lineHeight(scale);
    canvas.text(mText, {mBounds.x, mBounds.y + (mBounds.height - lineHeight) * 0.5f}, mBounds.width, color, scale, Align::Center);

    // The underline sits under the text; hover makes it fully opaque.
    float const textWidth = std::min(canvas.textWidth(mText, scale), mBounds.width);
    float const x         = mBounds.x + (mBounds.width - textWidth) * 0.5f;
    float const y         = mBounds.y + mBounds.height - kPadY;
    canvas.fill({x, y, textWidth, 1.f}, color, mHoveredState ? 1.f : 0.55f);
}

} // namespace bul
