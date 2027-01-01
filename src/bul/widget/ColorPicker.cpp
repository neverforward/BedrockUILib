#include "bul/Spec.h"

#include "bul/widget/ColorPicker.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <utility>

#include "bul/Theme.h"

namespace bul {

namespace {

constexpr float kPanelWidth   = 210.f;
constexpr float kPanelPad     = 8.f;
constexpr float kHueWidth     = 10.f;
constexpr float kGap          = 8.f;
constexpr float kSvHeight     = 112.f;
constexpr float kAlphaHeight  = 8.f;
constexpr float kFieldPadX    = 6.f;
constexpr float kSwatch       = 12.f;
constexpr float kSwatchGap    = 4.f;
constexpr float kPanelGap     = 4.f;
constexpr float kActionGap    = 6.f;
constexpr float kClearWidth   = 36.f;
constexpr float kConfirmWidth = 44.f;

[[nodiscard]] float clamp01(float value) noexcept { return std::clamp(value, 0.f, 1.f); }

void rgbToHsv(Rgba color, float& hue, float& saturation, float& value) noexcept {
    float const r   = clamp01(color.r);
    float const g   = clamp01(color.g);
    float const b   = clamp01(color.b);
    float const max = std::max({r, g, b});
    float const min = std::min({r, g, b});
    float const d   = max - min;
    value           = max;
    saturation      = max <= 0.f ? 0.f : d / max;
    if (d <= 0.f) {
        hue = 0.f;
        return;
    }
    if (max == r) {
        hue = std::fmod((g - b) / d + 6.f, 6.f);
    } else if (max == g) {
        hue = (b - r) / d + 2.f;
    } else {
        hue = (r - g) / d + 4.f;
    }
    hue *= 60.f;
}

[[nodiscard]] Rgba hsvToRgb(float hue, float saturation, float value, float alpha) noexcept {
    hue           = std::fmod(std::fmod(hue, 360.f) + 360.f, 360.f);
    saturation    = clamp01(saturation);
    value         = clamp01(value);
    float const c = value * saturation;
    float const x = c * (1.f - std::fabs(std::fmod(hue / 60.f, 2.f) - 1.f));
    float const m = value - c;
    float       r = 0.f;
    float       g = 0.f;
    float       b = 0.f;
    if (hue < 60.f) {
        r = c;
        g = x;
    } else if (hue < 120.f) {
        r = x;
        g = c;
    } else if (hue < 180.f) {
        g = c;
        b = x;
    } else if (hue < 240.f) {
        g = x;
        b = c;
    } else if (hue < 300.f) {
        r = x;
        b = c;
    } else {
        r = c;
        b = x;
    }
    return {r + m, g + m, b + m, clamp01(alpha)};
}

void rgbToHsl(Rgba color, float& hue, float& saturation, float& lightness) noexcept {
    float const r   = clamp01(color.r);
    float const g   = clamp01(color.g);
    float const b   = clamp01(color.b);
    float const max = std::max({r, g, b});
    float const min = std::min({r, g, b});
    float const d   = max - min;
    lightness       = (max + min) / 2.f;
    if (d <= 0.f) {
        hue        = 0.f;
        saturation = 0.f;
        return;
    }
    saturation = lightness > 0.5f ? d / (2.f - max - min) : d / (max + min);
    if (max == r) {
        hue = std::fmod((g - b) / d + 6.f, 6.f);
    } else if (max == g) {
        hue = (b - r) / d + 2.f;
    } else {
        hue = (r - g) / d + 4.f;
    }
    hue *= 60.f;
}

[[nodiscard]] std::string formatAlpha(float alpha) {
    char buffer[32]{};
    std::snprintf(buffer, sizeof(buffer), "%.2f", alpha);
    std::string text{buffer};
    while (!text.empty() && text.back() == '0') {
        text.pop_back();
    }
    if (!text.empty() && text.back() == '.') {
        text.pop_back();
    }
    return text.empty() ? "0" : text;
}

[[nodiscard]] int hexDigit(char c) noexcept {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

void fillCircle(Canvas& canvas, Point topLeft, float diameter, Rgba color, float alpha) {
    int const   size   = static_cast<int>(std::round(diameter));
    float const radius = diameter / 2.f;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float const dx = static_cast<float>(x) + 0.5f - radius;
            float const dy = static_cast<float>(y) + 0.5f - radius;
            if (dx * dx + dy * dy > radius * radius) {
                continue;
            }
            canvas.fill({topLeft.x + static_cast<float>(x), topLeft.y + static_cast<float>(y), 1.f, 1.f}, color, alpha);
        }
    }
}

[[nodiscard]] float luminance(Rgba color) noexcept { return 0.299f * color.r + 0.587f * color.g + 0.114f * color.b; }

[[nodiscard]] std::string hexFor(Rgba color, bool showAlpha) {
    int const r = static_cast<int>(std::lround(clamp01(color.r) * 255.f));
    int const g = static_cast<int>(std::lround(clamp01(color.g) * 255.f));
    int const b = static_cast<int>(std::lround(clamp01(color.b) * 255.f));
    char      buffer[16]{};
    if (showAlpha) {
        int const a = static_cast<int>(std::lround(clamp01(color.a) * 255.f));
        std::snprintf(buffer, sizeof(buffer), "#%02X%02X%02X%02X", r, g, b, a);
    } else {
        std::snprintf(buffer, sizeof(buffer), "#%02X%02X%02X", r, g, b);
    }
    return buffer;
}

} // namespace

ColorPicker::ColorPicker(Rgba value) : mValue(value), mActive(value) { syncActiveFromValue(); }

ColorPicker& ColorPicker::value(Rgba color) {
    mValue = color;
    mEmpty = false;
    if (mOpen) {
        syncActiveFromValue();
    }
    return *this;
}

ColorPicker& ColorPicker::clear() {
    if (disabled()) {
        return *this;
    }
    bool const changed = !mEmpty || mValue != Rgba{};
    mValue             = Rgba{};
    mEmpty             = true;
    setOpen(false);
    if (changed && mOnChange) {
        mOnChange(mValue);
    }
    return *this;
}

ColorPicker& ColorPicker::disabled(bool value) {
    mLocalDisabled = value;
    if (value) {
        cancel();
    }
    return *this;
}

ColorPicker& ColorPicker::size(Size value) noexcept {
    mSize = value;
    return *this;
}

ColorPicker& ColorPicker::showAlpha(bool value) noexcept {
    mShowAlpha = value;
    return *this;
}

ColorPicker& ColorPicker::colorFormat(Format value) noexcept {
    mFormat = value;
    return *this;
}

ColorPicker& ColorPicker::predefine(std::vector<Rgba> colors) {
    mPredefine = std::move(colors);
    return *this;
}

ColorPicker& ColorPicker::onChange(std::function<void(Rgba)> callback) {
    mOnChange = std::move(callback);
    return *this;
}

ColorPicker& ColorPicker::onActiveChange(std::function<void(Rgba)> callback) {
    mOnActiveChange = std::move(callback);
    return *this;
}

ColorPicker& ColorPicker::open(bool value) {
    setOpen(value);
    return *this;
}

ColorPicker& ColorPicker::clearText(std::string text) {
    mClearText = std::move(text);
    return *this;
}

ColorPicker& ColorPicker::confirmText(std::string text) {
    mConfirmText = std::move(text);
    return *this;
}

void ColorPicker::setOpen(bool value) {
    if (disabled() && value) {
        return;
    }
    if (mOpen == value) {
        return;
    }
    mOpen      = value;
    mEditing   = false;
    mEditFresh = false;
    mDrag      = Drag::None;
    if (mOpen) {
        syncActiveFromValue();
    }
}

void ColorPicker::syncActiveFromValue() {
    rgbToHsv(mValue, mHue, mSat, mVal);
    if (mEmpty) {
        mHue   = 0.f;
        mSat   = 0.f;
        mVal   = 0.f;
        mAlpha = 0.f;
    } else {
        mAlpha = mShowAlpha ? clamp01(mValue.a) : 1.f;
    }
    mActive = activeColor();
}

Rgba ColorPicker::activeColor() const { return hsvToRgb(mHue, mSat, mVal, mShowAlpha ? mAlpha : 1.f); }

void ColorPicker::applyActive() {
    Rgba const next = activeColor();
    if (next != mActive) {
        mActive = next;
        mEmpty  = false;
        if (mOnActiveChange) {
            mOnActiveChange(mActive);
        }
    }
}

void ColorPicker::commit() {
    Rgba const next    = activeColor();
    bool const changed = mEmpty || next != mValue;
    mValue             = next;
    mEmpty             = false;
    mEditing           = false;
    mEditFresh         = false;
    setOpen(false);
    if (changed && mOnChange) {
        mOnChange(mValue);
    }
}

void ColorPicker::cancel() {
    mEditing   = false;
    mEditFresh = false;
    mDrag      = Drag::None;
    setOpen(false);
}

std::string ColorPicker::hexText() const {
    if (mEmpty) {
        return {};
    }
    return hexFor(mValue, mShowAlpha);
}

std::string ColorPicker::valueText() const {
    if (mEmpty) {
        return {};
    }
    if (mFormat == Format::Hex) {
        return hexText();
    }
    int const r = static_cast<int>(std::lround(clamp01(mValue.r) * 255.f));
    int const g = static_cast<int>(std::lround(clamp01(mValue.g) * 255.f));
    int const b = static_cast<int>(std::lround(clamp01(mValue.b) * 255.f));
    if (mFormat == Format::Rgb) {
        if (mShowAlpha) {
            return "rgba(" + std::to_string(r) + ", " + std::to_string(g) + ", " + std::to_string(b) + ", "
                 + formatAlpha(mValue.a) + ")";
        }
        return "rgb(" + std::to_string(r) + ", " + std::to_string(g) + ", " + std::to_string(b) + ")";
    }
    if (mFormat == Format::Hsl) {
        float h = 0.f;
        float s = 0.f;
        float l = 0.f;
        rgbToHsl(mValue, h, s, l);
        std::string text  = mShowAlpha ? "hsla(" : "hsl(";
        text             += std::to_string(static_cast<int>(std::lround(h))) + ", "
                          + std::to_string(static_cast<int>(std::lround(s * 100.f))) + "%, "
                          + std::to_string(static_cast<int>(std::lround(l * 100.f))) + "%";
        if (mShowAlpha) {
            text += ", " + formatAlpha(mValue.a);
        }
        return text + ")";
    }
    float h = 0.f;
    float s = 0.f;
    float v = 0.f;
    rgbToHsv(mValue, h, s, v);
    std::string text  = mShowAlpha ? "hsva(" : "hsv(";
    text             += std::to_string(static_cast<int>(std::lround(h))) + ", "
                      + std::to_string(static_cast<int>(std::lround(s * 100.f))) + "%, "
                      + std::to_string(static_cast<int>(std::lround(v * 100.f))) + "%";
    if (mShowAlpha) {
        text += ", " + formatAlpha(mValue.a);
    }
    return text + ")";
}

bool ColorPicker::parseEditText() {
    std::string text = mEditText;
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
        text.erase(text.begin());
    }
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
        text.pop_back();
    }
    if (!text.empty() && text.front() == '#') {
        text.erase(text.begin());
    }
    if (text.size() == 3) {
        std::string expanded;
        for (char const c : text) {
            expanded += c;
            expanded += c;
        }
        text = std::move(expanded);
    }
    if (text.size() != 6 && text.size() != 8) {
        mEditing = false;
        return false;
    }
    for (char const c : text) {
        if (hexDigit(c) < 0) {
            mEditing = false;
            return false;
        }
    }
    auto const byte = [&text](std::size_t index) {
        return static_cast<float>((hexDigit(text[index]) << 4) | hexDigit(text[index + 1])) / 255.f;
    };
    Rgba color{byte(0), byte(2), byte(4), text.size() == 8 ? byte(6) : 1.f};
    mEditing   = false;
    mEditFresh = false;
    mEmpty     = false;
    rgbToHsv(color, mHue, mSat, mVal);
    mAlpha = mShowAlpha ? clamp01(color.a) : 1.f;
    applyActive();
    return true;
}

float ColorPicker::triggerSide() const noexcept {
    switch (mSize) {
    case Size::Small:
        return 22.f;
    case Size::Mini:
        return 18.f;
    case Size::Medium:
    default:
        return 26.f;
    }
}

bul::Size ColorPicker::measureContent(float, Theme const&, Canvas const&) const {
    float const side = triggerSide();
    return {side + mMargin.horizontal(), side + mMargin.vertical()};
}

void ColorPicker::buildPanel(Theme const& theme, Canvas const& canvas) {
    mPanel                   = Panel{};
    float const contentWidth = kPanelWidth - 2.f * kPanelPad;
    mPanel.rowHeight         = std::max(19.f, canvas.lineHeight(theme.fontScale) + 10.f);
    mPanel.swatch            = kSwatch;
    mPanel.swatchGap         = kSwatchGap;
    mPanel.columns =
        std::max<std::size_t>(1, static_cast<std::size_t>((contentWidth + kSwatchGap) / (kSwatch + kSwatchGap)));

    float       preHeight = 0.f;
    float const preY      = mPopup.y + kPanelPad;
    if (!mPredefine.empty()) {
        std::size_t const rows = (mPredefine.size() + mPanel.columns - 1) / mPanel.columns;
        preHeight              = static_cast<float>(rows) * kSwatch + static_cast<float>(rows - 1) * kSwatchGap + 6.f;
        mPanel.swatches        = {mPopup.x + kPanelPad, preY, contentWidth, preHeight - 6.f};
    }

    float const svY = mPopup.y + kPanelPad + preHeight;
    float const svW = contentWidth - kHueWidth - kGap;
    mPanel.sv       = {mPopup.x + kPanelPad, svY, svW, kSvHeight};
    mPanel.hue      = {mPanel.sv.right() + kGap, svY, kHueWidth, kSvHeight};

    float bottom = svY + kSvHeight;
    if (mShowAlpha) {
        mPanel.alpha = {mPanel.sv.x, bottom + 6.f, svW, kAlphaHeight};
        bottom       = mPanel.alpha.bottom();
    }

    float const rowY   = bottom + 6.f;
    float const fieldW = contentWidth - kConfirmWidth - kClearWidth - 2.f * kActionGap;
    mPanel.field       = {mPopup.x + kPanelPad, rowY, fieldW, mPanel.rowHeight};
    mPanel.clear       = {mPanel.field.right() + kActionGap, rowY, kClearWidth, mPanel.rowHeight};
    mPanel.confirm     = {mPanel.clear.right() + kActionGap, rowY, kConfirmWidth, mPanel.rowHeight};
}

void ColorPicker::layout(Rect const& outer, Theme const& theme, Canvas const& canvas) {
    Widget::layout(outer, theme, canvas);

    float const contentWidth = kPanelWidth - 2.f * kPanelPad;
    float const rowHeight    = std::max(19.f, canvas.lineHeight(theme.fontScale) + 10.f);
    float       preHeight    = 0.f;
    if (!mPredefine.empty()) {
        std::size_t const columns =
            std::max<std::size_t>(1, static_cast<std::size_t>((contentWidth + kSwatchGap) / (kSwatch + kSwatchGap)));
        std::size_t const rows = (mPredefine.size() + columns - 1) / columns;
        preHeight              = static_cast<float>(rows) * kSwatch + static_cast<float>(rows - 1) * kSwatchGap + 6.f;
    }
    float const alphaBlock = mShowAlpha ? (6.f + kAlphaHeight) : 0.f;
    float const height     = kPanelPad + preHeight + kSvHeight + alphaBlock + 6.f + rowHeight + kPanelPad;
    mPopup                 = {mBounds.x, mBounds.bottom() + kPanelGap, kPanelWidth, height};
    buildPanel(theme, canvas);
}

void ColorPicker::paintContent(Canvas& canvas, Theme const& theme) const {
    float const fade    = disabled() ? 0.5f : 1.f;
    Rgba        surface = (mFocused || mOpen || (mHovered && !disabled())) ? theme.buttonHover : theme.button;
    Rgba        border  = (mFocused || mOpen) ? theme.accent : theme.panelBorder;
    if (theme.background) {
        surface = *theme.background;
    }
    if (theme.border) {
        border = *theme.border;
    }
    Widget::paintBox(canvas, mBounds, theme.borderRadius, surface, fade, 1.f);
    Widget::paintBorder(canvas, mBounds, theme.borderRadius, border, 1.f, fade);

    float const inset = 3.f;
    Rect const  swatch{
        mBounds.x + inset,
        mBounds.y + inset,
        std::max(mBounds.width - 2.f * inset, 0.f),
        std::max(mBounds.height - 2.f * inset, 0.f),
    };
    if (!mEmpty) {
        Widget::paintBox(canvas, swatch, theme.borderRadius, mValue, fade, 0.f);
    }

    // A small downward chevron centred on the swatch, in a contrasting colour.
    Rgba const ink =
        mEmpty ? theme.textMuted : (luminance(mValue) > 0.55f ? Rgba::fromRgb(0x1F2329) : Rgba{1.f, 1.f, 1.f, 1.f});
    float const side = std::min(swatch.width, swatch.height);
    float const cx   = swatch.x + swatch.width * 0.5f;
    float const cy   = swatch.y + swatch.height * 0.5f;
    float const full = std::max(4.f, side * 0.42f);
    for (int row = 0; row < 3; ++row) {
        float const w = full * static_cast<float>(3 - row) / 3.f;
        canvas.fill({cx - w * 0.5f, cy - 1.f + static_cast<float>(row), w, 1.f}, ink, fade);
    }
}

void ColorPicker::paintOverlayContent(Canvas& canvas, Theme const& theme) const {
    if (!mOpen) {
        return;
    }
    Widget::paintBox(canvas, mPopup, theme.borderRadius, theme.panel, 1.f, 1.f);
    Widget::paintBorder(canvas, mPopup, theme.borderRadius, theme.panelBorder, 1.f, 1.f);

    Panel const& p = mPanel;

    // Predefine swatches.
    if (!mPredefine.empty() && p.columns > 0) {
        for (std::size_t i = 0; i < mPredefine.size(); ++i) {
            std::size_t const col = i % p.columns;
            std::size_t const row = i / p.columns;
            Rect const        rect{
                p.swatches.x + static_cast<float>(col) * (p.swatch + p.swatchGap),
                p.swatches.y + static_cast<float>(row) * (p.swatch + p.swatchGap),
                p.swatch,
                p.swatch,
            };
            Widget::paintBox(canvas, rect, theme.borderRadius, mPredefine[i], 1.f, 0.f);
            Rgba const edge = (!mEmpty && mPredefine[i] == mActive) ? theme.accent : theme.panelBorder;
            Widget::paintBorder(canvas, rect, theme.borderRadius, edge, 1.f, 1.f);
        }
    }

    // Saturation / value square.
    if (p.sv.width > 0.f && p.sv.height > 0.f) {
        constexpr int kCols = 16;
        constexpr int kRows = 12;
        float const   cw    = p.sv.width / static_cast<float>(kCols);
        float const   ch    = p.sv.height / static_cast<float>(kRows);
        for (int row = 0; row < kRows; ++row) {
            for (int col = 0; col < kCols; ++col) {
                float const s = (static_cast<float>(col) + 0.5f) / static_cast<float>(kCols);
                float const v = 1.f - (static_cast<float>(row) + 0.5f) / static_cast<float>(kRows);
                canvas.fill(
                    {p.sv.x + static_cast<float>(col) * cw,
                     p.sv.y + static_cast<float>(row) * ch,
                     cw + 0.5f,
                     ch + 0.5f},
                    hsvToRgb(mHue, s, v, 1.f),
                    1.f
                );
            }
        }
        Point const knob{p.sv.x + mSat * p.sv.width, p.sv.y + (1.f - mVal) * p.sv.height};
        fillCircle(canvas, {knob.x - 4.f, knob.y - 4.f}, 8.f, Rgba{1.f, 1.f, 1.f, 1.f}, 1.f);
        fillCircle(canvas, {knob.x - 2.5f, knob.y - 2.5f}, 5.f, hsvToRgb(mHue, mSat, mVal, 1.f), 1.f);
    }

    // Hue strip.
    if (p.hue.height > 0.f) {
        constexpr int kBands = 24;
        float const   bh     = p.hue.height / static_cast<float>(kBands);
        for (int i = 0; i < kBands; ++i) {
            float const hue = (static_cast<float>(i) + 0.5f) / static_cast<float>(kBands) * 360.f;
            canvas.fill(
                {p.hue.x, p.hue.y + static_cast<float>(i) * bh, p.hue.width, bh + 0.5f},
                hsvToRgb(hue, 1.f, 1.f, 1.f),
                1.f
            );
        }
        float const y = p.hue.y + (mHue / 360.f) * p.hue.height;
        canvas.fill({p.hue.x - 2.f, y - 1.5f, p.hue.width + 4.f, 3.f}, Rgba{1.f, 1.f, 1.f, 1.f}, 1.f);
    }

    // Alpha strip.
    if (mShowAlpha && p.alpha.width > 0.f && p.alpha.height > 0.f) {
        constexpr int kBands = 16;
        float const   bw     = p.alpha.width / static_cast<float>(kBands);
        Rgba const    base   = hsvToRgb(mHue, mSat, mVal, 1.f);
        for (int i = 0; i < kBands; ++i) {
            float const t = (static_cast<float>(i) + 0.5f) / static_cast<float>(kBands);
            canvas.fill(
                {p.alpha.x + static_cast<float>(i) * bw, p.alpha.y, bw + 0.5f, p.alpha.height},
                base.withAlpha(t),
                1.f
            );
        }
        Widget::paintBorder(canvas, p.alpha, 0.f, theme.panelBorder, 1.f, 1.f);
        float const x = p.alpha.x + mAlpha * p.alpha.width;
        canvas.fill({x - 1.5f, p.alpha.y - 1.5f, 3.f, p.alpha.height + 3.f}, Rgba{1.f, 1.f, 1.f, 1.f}, 1.f);
    }

    // Value text field.
    float const scale      = theme.fontScale;
    float const lineHeight = canvas.lineHeight(scale);
    Widget::paintBox(canvas, p.field, theme.borderRadius, theme.input, 1.f, 1.f);
    Widget::paintBorder(canvas, p.field, theme.borderRadius, mEditing ? theme.accent : theme.inputBorder, 1.f, 1.f);
    // The field follows the colour shown in the panel while dragging, not the
    // committed value; editing shows the typed text.
    std::string const text  = mEditing ? mEditText : (mEmpty ? std::string{} : hexFor(mActive, mShowAlpha));
    float const       textY = p.field.y + (p.field.height - lineHeight) * 0.5f;
    if (!text.empty()) {
        canvas.text(text, {p.field.x + kFieldPadX, textY}, 0.f, theme.text, scale, Align::Left);
    }
    if (mEditing) {
        float const caretX = p.field.x + kFieldPadX + canvas.textWidth(text, scale) + 1.f;
        canvas.fill({caretX, textY, 1.f, lineHeight}, theme.text, 1.f);
    }

    // Clear: a text-only button. OK: a filled primary button.
    canvas.text(
        mClearText,
        {p.clear.x, p.clear.y + (p.clear.height - lineHeight) * 0.5f},
        p.clear.width,
        theme.accent,
        scale,
        Align::Center
    );
    bool const okHover   = p.confirm.contains(mPointer);
    Rgba const okSurface = okHover ? theme.primaryHover : theme.primary;
    Widget::paintBox(canvas, p.confirm, theme.borderRadius, okSurface, 1.f, 1.f);
    Widget::paintBorder(canvas, p.confirm, theme.borderRadius, okSurface, 1.f, 1.f);
    canvas.text(
        mConfirmText,
        {p.confirm.x, p.confirm.y + (p.confirm.height - lineHeight) * 0.5f},
        p.confirm.width,
        theme.primaryText,
        scale,
        Align::Center
    );
}

void ColorPicker::activate() {
    if (disabled()) {
        return;
    }
    if (mOpen) {
        cancel();
    } else {
        setOpen(true);
    }
}

void ColorPicker::activateAt(Point point) {
    if (disabled()) {
        return;
    }
    if (!mOpen) {
        setOpen(true);
        return;
    }
    if (!mPopup.contains(point)) {
        cancel();
    }
}

void ColorPicker::collectOverlays(std::vector<Widget*>& out) {
    if (mOpen) {
        out.push_back(this);
    }
}

Widget* ColorPicker::overlayHitTest(Point) { return mOpen ? this : nullptr; }

void ColorPicker::dismissOverlay() { cancel(); }

void ColorPicker::updateSaturationValue(Point point) {
    Panel const& p = mPanel;
    if (p.sv.width <= 0.f || p.sv.height <= 0.f) {
        return;
    }
    mSat = clamp01((point.x - p.sv.x) / p.sv.width);
    mVal = 1.f - clamp01((point.y - p.sv.y) / p.sv.height);
    applyActive();
}

void ColorPicker::updateHue(Point point) {
    Panel const& p = mPanel;
    if (p.hue.height <= 0.f) {
        return;
    }
    mHue = clamp01((point.y - p.hue.y) / p.hue.height) * 360.f;
    applyActive();
}

void ColorPicker::updateAlpha(Point point) {
    Panel const& p = mPanel;
    if (p.alpha.width <= 0.f) {
        return;
    }
    mAlpha = clamp01((point.x - p.alpha.x) / p.alpha.width);
    applyActive();
}

void ColorPicker::setActiveColor(Rgba color) {
    rgbToHsv(color, mHue, mSat, mVal);
    mAlpha = mShowAlpha ? clamp01(color.a) : 1.f;
    applyActive();
}

int ColorPicker::swatchAt(Point point) const noexcept {
    Panel const& p = mPanel;
    if (mPredefine.empty() || p.swatch <= 0.f || p.swatches.width <= 0.f) {
        return -1;
    }
    if (point.x < p.swatches.x || point.y < p.swatches.y) {
        return -1;
    }
    float const cell = p.swatch + p.swatchGap;
    auto const  col  = static_cast<std::size_t>((point.x - p.swatches.x) / cell);
    auto const  row  = static_cast<std::size_t>((point.y - p.swatches.y) / cell);
    if (col >= p.columns) {
        return -1;
    }
    std::size_t const index = row * p.columns + col;
    if (index >= mPredefine.size()) {
        return -1;
    }
    Rect const rect{
        p.swatches.x + static_cast<float>(col) * cell,
        p.swatches.y + static_cast<float>(row) * cell,
        p.swatch,
        p.swatch,
    };
    return rect.contains(point) ? static_cast<int>(index) : -1;
}

bool ColorPicker::press(Point point) {
    if (disabled() || !mOpen) {
        return false;
    }
    Panel const& p = mPanel;
    if (!mPopup.contains(point)) {
        return false;
    }
    if (mEditing && !p.field.contains(point)) {
        mEditing = false;
    }
    if (p.sv.contains(point)) {
        mEditing = false;
        mDrag    = Drag::SaturationValue;
        updateSaturationValue(point);
        return true;
    }
    if (p.hue.contains(point)) {
        mEditing = false;
        mDrag    = Drag::Hue;
        updateHue(point);
        return true;
    }
    if (mShowAlpha && p.alpha.contains(point)) {
        mEditing = false;
        mDrag    = Drag::Alpha;
        updateAlpha(point);
        return true;
    }
    if (int const index = swatchAt(point); index >= 0) {
        mEditing = false;
        setActiveColor(mPredefine[static_cast<std::size_t>(index)]);
        return true;
    }
    if (p.field.contains(point)) {
        mEditing   = true;
        mEditFresh = true;
        mEditText  = mEmpty ? std::string{} : hexFor(mActive, mShowAlpha);
        return true;
    }
    if (p.clear.contains(point)) {
        clear();
        return true;
    }
    if (p.confirm.contains(point)) {
        commit();
        return true;
    }
    return true;
}

void ColorPicker::drag(Point point) {
    if (disabled() || !mOpen) {
        return;
    }
    switch (mDrag) {
    case Drag::SaturationValue:
        updateSaturationValue(point);
        break;
    case Drag::Hue:
        updateHue(point);
        break;
    case Drag::Alpha:
        updateAlpha(point);
        break;
    case Drag::None:
    default:
        break;
    }
}

void ColorPicker::release() { mDrag = Drag::None; }

void ColorPicker::textInput(std::string_view text) {
    if (disabled() || !mOpen || !mEditing) {
        return;
    }
    if (mEditFresh) {
        // The first typed character replaces the shown value, like selecting all
        // of it when the field is entered.
        mEditText.clear();
        mEditFresh = false;
    }
    for (char const c : text) {
        if (mEditText.size() >= 9) {
            break;
        }
        if (c == '#' || hexDigit(c) >= 0) {
            mEditText += c;
        }
    }
}

bool ColorPicker::key(KeyStroke const& stroke) {
    if (disabled() || !mOpen) {
        return false;
    }
    switch (stroke.key) {
    case Key::Escape:
        cancel();
        return true;
    case Key::Enter:
        if (mEditing) {
            (void)parseEditText();
            return true;
        }
        commit();
        return true;
    case Key::Backspace:
    case Key::Delete:
        if (mEditing) {
            mEditFresh = false;
            if (!mEditText.empty()) {
                mEditText.pop_back();
            }
            return true;
        }
        return false;
    default:
        return false;
    }
}

ColorPicker& ColorPicker::apply(spec::ColorPicker const& node) {
    value(node.value);
    disabled(node.disabled);
    size(node.size);
    showAlpha(node.showAlpha);
    colorFormat(node.colorFormat);
    predefine(node.predefine);
    if (node.clearText) {
        clearText(*node.clearText);
    }
    if (node.confirmText) {
        confirmText(*node.confirmText);
    }
    if (node.onChange) {
        onChange(node.onChange);
    }
    if (node.onActiveChange) {
        onActiveChange(node.onActiveChange);
    }
    return *this;
}

} // namespace bul
