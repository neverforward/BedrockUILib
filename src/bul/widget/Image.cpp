#include "bul/widget/Image.h"

#include <algorithm>
#include <utility>

#include "bul/Spec.h"
#include "bul/Theme.h"

namespace bul {

namespace {

/// A texture the canvas does not know measures as a 16 unit square, the size of
/// the vanilla UI icons, so an image widget stays visible while it resolves.
constexpr float kFallbackSize = 16.f;

[[nodiscard]] Size naturalSize(Canvas const& canvas, std::string_view source) {
    Size const known = canvas.imageSize(source);
    return {
        known.width > 0.f ? known.width : kFallbackSize,
        known.height > 0.f ? known.height : kFallbackSize,
    };
}

} // namespace

Image::Image(std::string source, Fit fit) : mSource(std::move(source)), mFit(fit) {}

Image& Image::source(std::string value) {
    mSource = std::move(value);
    return *this;
}

Image& Image::fit(Fit value) noexcept {
    mFit = value;
    return *this;
}

Image& Image::tint(Rgba value) noexcept {
    mTint = value;
    return *this;
}

Size Image::measureContent(float availableWidth, Theme const&, Canvas const& canvas) const {
    Size size = naturalSize(canvas, mSource);
    if (availableWidth > 0.f) {
        size.width = std::min(size.width, availableWidth);
    }
    return size;
}

void Image::paintContent(Canvas& canvas, Theme const&) const {
    if (mSource.empty()) {
        return;
    }

    Size const natural = naturalSize(canvas, mSource);
    Rect       target  = mBounds;
    if (mFit != Fit::Stretch && mBounds.width > 0.f && mBounds.height > 0.f) {
        float const scaleX = mBounds.width / natural.width;
        float const scaleY = mBounds.height / natural.height;
        float const scale  = mFit == Fit::Contain ? std::min(scaleX, scaleY) : std::max(scaleX, scaleY);
        float const width  = natural.width * scale;
        float const height = natural.height * scale;
        target             = {
            mBounds.x + (mBounds.width - width) / 2.f,
            mBounds.y + (mBounds.height - height) / 2.f,
            width,
            height,
        };
    }

    if (mFit == Fit::Cover) {
        // Cover crops the overflow at the widget's own bounds.
        canvas.pushClip(mBounds);
        canvas.image(target, mSource, mTint);
        canvas.popClip();
        return;
    }
    canvas.image(target, mSource, mTint);
}

Image& Image::apply(spec::Image const& node) {
    source(node.source);
    fit(node.fit);
    if (node.tint) {
        tint(*node.tint);
    }
    return *this;
}

} // namespace bul
