#include "bul/widget/Slider.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>

#include "bul/Spec.h"
#include "bul/Theme.h"

namespace bul {

namespace {

constexpr float            kHeight      = 20.f;
constexpr float            kPadX        = 8.f;
constexpr float            kMinWidth    = 60.f;
constexpr float            kThumbWidth  = 5.f;
constexpr float            kThumbInset  = 1.f;
constexpr float            kThumbRadius = 2.f;
constexpr float            kTrackRadius = 2.f;
constexpr float            kBorder      = 1.f;
constexpr float            kDisabled    = 0.5f;
constexpr float            kInvalidCast = 0.45f;

} // namespace

Slider::Slider() = default;

Slider& Slider::text(std::string value) {
    mText = std::move(value);
    return *this;
}

Slider& Slider::minimum(float value) noexcept {
    mMinimum = value;
    if (mMaximum < mMinimum) {
        mMaximum = mMinimum;
    }
    mValue = clampValue(mValue);
    return *this;
}

Slider& Slider::maximum(float value) noexcept {
    mMaximum = value;
    if (mMinimum > mMaximum) {
        mMinimum = mMaximum;
    }
    mValue = clampValue(mValue);
    return *this;
}

Slider& Slider::step(float value) noexcept {
    mStep  = value > 0.f ? value : 0.f;
    mValue = clampValue(mValue);
    return *this;
}

Slider& Slider::value(float value) noexcept {
    mValue = clampValue(value);
    return *this;
}

Slider& Slider::onValueChange(std::function<void(float)> callback) {
    mOnValueChange = std::move(callback);
    return *this;
}

Slider& Slider::disabled(bool value) {
    mLocalDisabled = value;
    return *this;
}

Slider& Slider::readOnly(bool value) {
    mLocalReadOnly = value;
    return *this;
}

Slider& Slider::invalid(bool value) {
    mLocalInvalid = value;
    return *this;
}

Slider& Slider::required(bool value) noexcept {
    mLocalRequired = value;
    return *this;
}

float Slider::clampValue(float raw) const noexcept {
    float low  = mMinimum;
    float high = mMaximum;
    if (high < low) {
        std::swap(low, high);
    }
    float value = std::clamp(raw, low, high);
    if (mStep > 0.f) {
        float const steps = std::round((value - low) / mStep);
        value             = std::clamp(low + steps * mStep, low, high);
    }
    return value;
}

float Slider::fraction() const noexcept {
    float const range = mMaximum - mMinimum;
    if (range <= 0.f) {
        return 0.f;
    }
    return std::clamp((mValue - mMinimum) / range, 0.f, 1.f);
}

std::string Slider::valueText() const {
    // Three decimals is enough for any step a player can drag to, and trimming
    // the zeros keeps "100" instead of "100.00" in a label the caller builds
    // from it.
    char buffer[64]{};
    std::snprintf(buffer, sizeof(buffer), "%.3f", static_cast<double>(mValue));
    std::string text{buffer};
    while (!text.empty() && text.back() == '0') {
        text.pop_back();
    }
    if (!text.empty() && text.back() == '.') {
        text.pop_back();
    }
    if (text == "-0") {
        text = "0";
    }
    return text;
}

float Slider::valueAt(Point point) const noexcept {
    float const thumbWidth = std::min(kThumbWidth, mBounds.width);
    float const travel     = std::max(mBounds.width - thumbWidth, 1.f);
    float const position   = (point.x - mBounds.x - thumbWidth / 2.f) / travel;
    float const fraction   = std::clamp(position, 0.f, 1.f);
    return mMinimum + fraction * (mMaximum - mMinimum);
}

void Slider::setFromInput(float raw) {
    float const next = clampValue(raw);
    if (next == mValue) {
        return;
    }
    mValue = next;
    if (mOnValueChange) {
        mOnValueChange(mValue);
    }
}

void Slider::stepBy(float delta) { setFromInput(mValue + delta); }

Size Slider::measureContent(float availableWidth, Theme const& theme, Canvas const& canvas) const {
    float const scale      = theme.fontScale;
    float const lineHeight = canvas.lineHeight(scale);
    float       width      = std::max(kMinWidth, canvas.textWidth(mText, scale) + 2.f * kPadX);
    if (availableWidth > 0.f) {
        width = std::min(width, availableWidth);
    }
    return {width, std::max(kHeight, lineHeight + 2.f)};
}

void Slider::paintContent(Canvas& canvas, Theme const& theme) const {
    float const scale      = theme.fontScale;
    float const lineHeight = canvas.lineHeight(scale);
    float const fade       = disabled() ? kDisabled : 1.f;
    bool const  invalid    = mLocalInvalid || mState.invalid;

    Rgba surface = (mFocused || (mHovered && !disabled())) ? theme.buttonHover : theme.button;
    Rgba border  = theme.panelBorder;
    Rgba ink     = theme.text;
    if (theme.background) {
        surface = *theme.background;
    }
    if (theme.border) {
        border = *theme.border;
    }
    if (theme.color) {
        ink = *theme.color;
    }
    Rgba const edge = invalid ? theme.invalid : border;

    // The track is the raised, rounded surface the game's own sliders use; the
    // invalid state is a red cast over it and a red edge.
    Widget::paintBox(canvas, mBounds, kTrackRadius, surface, fade, kBorder);
    if (invalid) {
        Widget::paintBox(canvas, mBounds, kTrackRadius, theme.invalid, fade * kInvalidCast, 0.f);
    }
    Widget::paintBorder(canvas, mBounds, kTrackRadius, edge, kBorder, fade);

    if (!mText.empty()) {
        canvas.text(
            mText,
            {mBounds.x, mBounds.y + (mBounds.height - lineHeight) / 2.f},
            mBounds.width,
            ink.withAlpha(fade),
            scale,
            Align::Center
        );
    }

    // The handle is a narrow bar over the label; its left edge travels the track
    // minus its own width so the two ends of the range sit at the two ends.
    float const thumbWidth  = std::min(kThumbWidth, mBounds.width);
    float const travel      = std::max(mBounds.width - thumbWidth, 0.f);
    float const thumbX      = mBounds.x + fraction() * travel;
    float const thumbHeight = std::max(mBounds.height - 2.f * kThumbInset, 0.f);
    Rect const  thumb{thumbX, mBounds.y + kThumbInset, thumbWidth, thumbHeight};
    Widget::paintBox(canvas, thumb, kThumbRadius, ink, fade, 0.f);
}

void Slider::activateAt(Point point) {
    if (disabled() || readOnly()) {
        return;
    }
    setFromInput(valueAt(point));
}

bool Slider::press(Point point) {
    if (disabled() || readOnly()) {
        return false;
    }
    setFromInput(valueAt(point));
    return true;
}

void Slider::drag(Point point) {
    if (disabled() || readOnly()) {
        return;
    }
    setFromInput(valueAt(point));
}

void Slider::release() {}

bool Slider::key(KeyStroke const& stroke) {
    if (disabled()) {
        return false;
    }
    float const range = mMaximum - mMinimum;
    float       unit  = mStep > 0.f ? mStep : range / 20.f;
    if (stroke.shift) {
        unit *= 10.f;
    }

    switch (stroke.key) {
    case Key::Left:
    case Key::Down:
        if (!readOnly()) {
            stepBy(-unit);
        }
        return true;
    case Key::Right:
    case Key::Up:
        if (!readOnly()) {
            stepBy(unit);
        }
        return true;
    case Key::Home:
        if (!readOnly()) {
            setFromInput(mMinimum);
        }
        return true;
    case Key::End:
        if (!readOnly()) {
            setFromInput(mMaximum);
        }
        return true;
    default:
        return false;
    }
}

Slider& Slider::apply(spec::Slider const& node) {
    text(node.text);
    minimum(node.minimum);
    maximum(node.maximum);
    step(node.step);
    value(node.value);
    readOnly(node.readOnly);
    disabled(node.disabled);
    invalid(node.invalid);
    required(node.required);
    if (node.onValueChange) {
        onValueChange(node.onValueChange);
    }
    return *this;
}

} // namespace bul
