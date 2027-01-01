#include "bul/widget/Tooltip.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "bul/Theme.h"

namespace bul {

namespace {

constexpr float kPadX         = 8.f;
constexpr float kPadY         = 6.f;
constexpr float kGap          = 6.f;
constexpr float kArrowDepth   = 5.f;
constexpr float kArrowWidth   = 7.f;
constexpr float kMaxTextWidth = 200.f;

[[nodiscard]] std::size_t nextCodePoint(std::string_view text, std::size_t index) noexcept {
    if (index >= text.size()) {
        return text.size();
    }
    std::size_t next = index + 1;
    while (next < text.size() && (static_cast<unsigned char>(text[next]) & 0xC0u) == 0x80u) {
        ++next;
    }
    return next;
}

/// Greedy word wrap: breaks at spaces, and cuts a word longer than a line on a
/// code point boundary (so CJK text without spaces still wraps).
std::vector<std::string> wrapText(Canvas const& canvas, std::string_view text, float maxWidth, float scale) {
    std::vector<std::string> lines;
    std::string              word;
    std::string              line;

    auto const splitLong = [&](std::string const& source) {
        std::string chunk;
        for (std::size_t i = 0; i < source.size();) {
            std::size_t const next      = nextCodePoint(source, i);
            std::string       candidate = chunk;
            candidate.append(source, i, next - i);
            if (!chunk.empty() && canvas.textWidth(candidate, scale) > maxWidth) {
                lines.push_back(chunk);
                chunk = source.substr(i, next - i);
            } else {
                chunk = std::move(candidate);
            }
            i = next;
        }
        return chunk;
    };
    auto const placeWord = [&](std::string const& token) {
        if (line.empty()) {
            if (canvas.textWidth(token, scale) <= maxWidth) {
                line = token;
            } else {
                line = splitLong(token);
                if (!line.empty() && canvas.textWidth(line, scale) > maxWidth) {
                    lines.push_back(line);
                    line.clear();
                }
            }
            return;
        }
        std::string candidate = line + " " + token;
        if (canvas.textWidth(candidate, scale) <= maxWidth) {
            line = std::move(candidate);
            return;
        }
        lines.push_back(line);
        line.clear();
        if (canvas.textWidth(token, scale) <= maxWidth) {
            line = token;
        } else {
            line = splitLong(token);
        }
    };

    std::size_t start = 0;
    for (;;) {
        std::size_t end = text.find('\n', start);
        if (end == std::string_view::npos) {
            end = text.size();
        }
        std::string_view const paragraph = text.substr(start, end - start);
        word.clear();
        line.clear();
        for (std::size_t i = 0; i < paragraph.size();) {
            std::size_t const next = nextCodePoint(paragraph, i);
            if (next - i == 1 && paragraph[i] == ' ') {
                if (!word.empty()) {
                    placeWord(word);
                    word.clear();
                }
            } else {
                word.append(paragraph, i, next - i);
            }
            i = next;
        }
        if (!word.empty()) {
            placeWord(word);
        }
        if (!line.empty()) {
            lines.push_back(line);
        }
        if (paragraph.empty()) {
            lines.push_back({});
        }
        if (end == text.size()) {
            break;
        }
        start = end + 1;
    }
    return lines;
}

[[nodiscard]] std::chrono::steady_clock::duration toDuration(float seconds) noexcept {
    return std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<float>(seconds));
}

[[nodiscard]] bool isTopFamily(Tooltip::Placement placement) noexcept {
    return placement == Tooltip::Placement::Top || placement == Tooltip::Placement::TopStart
        || placement == Tooltip::Placement::TopEnd;
}
[[nodiscard]] bool isBottomFamily(Tooltip::Placement placement) noexcept {
    return placement == Tooltip::Placement::Bottom || placement == Tooltip::Placement::BottomStart
        || placement == Tooltip::Placement::BottomEnd;
}
[[nodiscard]] bool isLeftFamily(Tooltip::Placement placement) noexcept {
    return placement == Tooltip::Placement::Left || placement == Tooltip::Placement::LeftStart
        || placement == Tooltip::Placement::LeftEnd;
}
[[nodiscard]] bool isRightFamily(Tooltip::Placement placement) noexcept {
    return placement == Tooltip::Placement::Right || placement == Tooltip::Placement::RightStart
        || placement == Tooltip::Placement::RightEnd;
}

void fillArrow(Canvas& canvas, Rect const& rect, bool down, bool up, bool right, bool left, Rgba color) {
    constexpr int kSteps = 5;
    if (down) {
        for (int i = 0; i < kSteps; ++i) {
            float const w = rect.width * (1.f - static_cast<float>(i) / static_cast<float>(kSteps));
            canvas.fill({rect.x + (rect.width - w) * 0.5f, rect.y + static_cast<float>(i), w, 1.f}, color, 1.f);
        }
    } else if (up) {
        for (int i = 0; i < kSteps; ++i) {
            float const w = rect.width * (static_cast<float>(i) + 1.f) / static_cast<float>(kSteps);
            canvas.fill({rect.x + (rect.width - w) * 0.5f, rect.y + static_cast<float>(i), w, 1.f}, color, 1.f);
        }
    } else if (right) {
        for (int i = 0; i < kSteps; ++i) {
            float const h = rect.height * (1.f - static_cast<float>(i) / static_cast<float>(kSteps));
            canvas.fill({rect.x + static_cast<float>(i), rect.y + (rect.height - h) * 0.5f, 1.f, h}, color, 1.f);
        }
    } else if (left) {
        for (int i = 0; i < kSteps; ++i) {
            float const h = rect.height * (static_cast<float>(i) + 1.f) / static_cast<float>(kSteps);
            canvas.fill({rect.x + static_cast<float>(i), rect.y + (rect.height - h) * 0.5f, 1.f, h}, color, 1.f);
        }
    }
}

} // namespace

Tooltip::Tooltip(std::unique_ptr<Widget> trigger) : Composite(std::move(trigger)) {}

Tooltip::Tooltip(std::string text, std::unique_ptr<Widget> trigger)
: Composite(std::move(trigger)),
  mText(std::move(text)) {}

Tooltip& Tooltip::content(std::string text) {
    mText = std::move(text);
    return *this;
}

Tooltip& Tooltip::effect(Effect value) noexcept {
    mEffect = value;
    return *this;
}

Tooltip& Tooltip::placement(Placement value) noexcept {
    mPlacement = value;
    return *this;
}

Tooltip& Tooltip::disabled(bool value) noexcept {
    mDisabled = value;
    if (value) {
        hideNow();
    }
    return *this;
}

Tooltip& Tooltip::offset(float value) noexcept {
    mOffset = value;
    return *this;
}

Tooltip& Tooltip::showArrow(bool value) noexcept {
    mShowArrow = value;
    return *this;
}

Tooltip& Tooltip::openDelay(float seconds) noexcept {
    mOpenDelay = seconds > 0.f ? seconds : 0.f;
    return *this;
}

Tooltip& Tooltip::hideAfter(float seconds) noexcept {
    mHideAfter = seconds > 0.f ? seconds : 0.f;
    return *this;
}

Tooltip& Tooltip::enterable(bool value) noexcept {
    mEnterable = value;
    return *this;
}

Tooltip& Tooltip::manual(bool value) noexcept {
    mManual = value;
    if (value) {
        mOpenPending = false;
    }
    return *this;
}

Tooltip& Tooltip::visible(bool value) {
    if (value) {
        if (!mDisabled) {
            mSuppressed = false;
            showNow();
        }
    } else {
        hideNow();
    }
    return *this;
}

Tooltip& Tooltip::show() { return visible(true); }

Tooltip& Tooltip::hide() { return visible(false); }

void Tooltip::showNow() {
    if (mDisabled || mText.empty()) {
        return;
    }
    mVisible     = true;
    mShownAt     = std::chrono::steady_clock::now();
    mOpenPending = false;
}

void Tooltip::hideNow() noexcept {
    mVisible     = false;
    mOpenPending = false;
}

Tooltip::ArrowDirection Tooltip::arrowDirection() const noexcept {
    if (isTopFamily(mPlacement)) {
        return ArrowDirection::Down;
    }
    if (isBottomFamily(mPlacement)) {
        return ArrowDirection::Up;
    }
    if (isLeftFamily(mPlacement)) {
        return ArrowDirection::Right;
    }
    if (isRightFamily(mPlacement)) {
        return ArrowDirection::Left;
    }
    return ArrowDirection::Left;
}

Widget* Tooltip::hitTest(Point point) {
    if (!displayed() || !mBounds.contains(point)) {
        return nullptr;
    }
    return this;
}

void Tooltip::layout(Rect const& outer, Theme const& theme, Canvas const& canvas) {
    Composite::layout(outer, theme, canvas);
    updateBubble(theme, canvas);
}

void Tooltip::updateBubble(Theme const& theme, Canvas const& canvas) {
    mTextLines.clear();
    mBubble     = {};
    mArrow      = {};
    mLineHeight = canvas.lineHeight(theme.fontScale);
    if (mText.empty()) {
        return;
    }
    float const scale = theme.fontScale;
    if (canvas.textWidth(mText, scale) <= kMaxTextWidth) {
        mTextLines.push_back(mText);
    } else {
        mTextLines = wrapText(canvas, mText, kMaxTextWidth, scale);
    }
    float contentWidth = 0.f;
    for (auto const& line : mTextLines) {
        contentWidth = std::max(contentWidth, canvas.textWidth(line, scale));
    }
    float const width  = contentWidth + 2.f * kPadX;
    float const height = static_cast<float>(mTextLines.size()) * mLineHeight + 2.f * kPadY;

    Rect const  anchor = Composite::content() != nullptr ? Composite::content()->bounds() : mBounds;
    float const gap    = kGap + mOffset;
    float       x      = 0.f;
    float       y      = 0.f;
    if (isTopFamily(mPlacement) || isBottomFamily(mPlacement)) {
        y = isTopFamily(mPlacement) ? anchor.y - gap - height : anchor.bottom() + gap;
        if (mPlacement == Placement::Top || mPlacement == Placement::Bottom) {
            x = anchor.x + (anchor.width - width) * 0.5f;
        } else if (mPlacement == Placement::TopStart || mPlacement == Placement::BottomStart) {
            x = anchor.x;
        } else {
            x = anchor.right() - width;
        }
    } else {
        x = isLeftFamily(mPlacement) ? anchor.x - gap - width : anchor.right() + gap;
        if (mPlacement == Placement::Left || mPlacement == Placement::Right) {
            y = anchor.y + (anchor.height - height) * 0.5f;
        } else if (mPlacement == Placement::LeftStart || mPlacement == Placement::RightStart) {
            y = anchor.y;
        } else {
            y = anchor.bottom() - height;
        }
    }
    mBubble = {x, y, width, height};

    if (!mShowArrow) {
        return;
    }
    float const anchorCenterX = anchor.x + anchor.width * 0.5f;
    float const anchorCenterY = anchor.y + anchor.height * 0.5f;
    if (isTopFamily(mPlacement) || isBottomFamily(mPlacement)) {
        float arrowX = anchorCenterX - kArrowWidth * 0.5f;
        if (width < kArrowWidth + 6.f) {
            arrowX = mBubble.x + (width - kArrowWidth) * 0.5f;
        } else {
            arrowX = std::clamp(arrowX, mBubble.x + 3.f, mBubble.right() - 3.f - kArrowWidth);
        }
        float const arrowY = isTopFamily(mPlacement) ? mBubble.bottom() : mBubble.y - kArrowDepth;
        mArrow             = {arrowX, arrowY, kArrowWidth, kArrowDepth};
    } else {
        float arrowY = anchorCenterY - kArrowWidth * 0.5f;
        if (height < kArrowWidth + 6.f) {
            arrowY = mBubble.y + (height - kArrowWidth) * 0.5f;
        } else {
            arrowY = std::clamp(arrowY, mBubble.y + 3.f, mBubble.bottom() - 3.f - kArrowWidth);
        }
        float const arrowX = isLeftFamily(mPlacement) ? mBubble.right() : mBubble.x - kArrowDepth;
        mArrow             = {arrowX, arrowY, kArrowDepth, kArrowWidth};
    }
}

void Tooltip::paintOverlayContent(Canvas& canvas, Theme const& theme) const {
    if (!mVisible || mText.empty() || mBubble.width <= 0.f) {
        return;
    }
    Rgba background{};
    Rgba ink{};
    Rgba border{};
    if (mEffect == Effect::Dark) {
        background = Rgba::fromRgb(0x303133);
        ink        = Rgba::fromRgb(0xFFFFFF);
        border     = Rgba::fromRgb(0x4C4D4F);
    } else {
        background = Rgba::fromRgb(0xFFFFFF);
        ink        = Rgba::fromRgb(0x303133);
        border     = Rgba::fromRgb(0xD4D7DE);
    }
    Widget::paintBox(canvas, mBubble, theme.borderRadius, background, 1.f, 1.f);
    Widget::paintBorder(canvas, mBubble, theme.borderRadius, border, 1.f, 1.f);
    if (mShowArrow && mArrow.width > 0.f) {
        ArrowDirection const dir = arrowDirection();
        fillArrow(
            canvas,
            mArrow,
            dir == ArrowDirection::Down,
            dir == ArrowDirection::Up,
            dir == ArrowDirection::Right,
            dir == ArrowDirection::Left,
            background
        );
    }
    float const scale = theme.fontScale;
    for (std::size_t i = 0; i < mTextLines.size(); ++i) {
        canvas.text(
            mTextLines[i],
            {mBubble.x + kPadX, mBubble.y + kPadY + static_cast<float>(i) * mLineHeight},
            0.f,
            ink,
            scale,
            Align::Left
        );
    }
}

void Tooltip::collectOverlays(std::vector<Widget*>& out) {
    Composite::collectOverlays(out);
    if (mVisible && !mText.empty()) {
        out.push_back(this);
    }
}

Widget* Tooltip::overlayHitTest(Point point) {
    if (!mVisible || mText.empty() || !mEnterable) {
        return nullptr;
    }
    return (mBubble.contains(point) || mArrow.contains(point)) ? this : nullptr;
}

void Tooltip::dismissOverlay() { hideNow(); }

void Tooltip::setHovered(bool hovered) {
    mHovered = hovered;
    if (!hovered) {
        mSuppressed  = false;
        mOpenPending = false;
        if (!mManual) {
            hideNow();
        }
        if (Composite::content() != nullptr && mChildHovered) {
            mChildHovered = false;
            Composite::content()->notifyHover(false);
        }
    }
}

void Tooltip::setPointer(Point point) {
    mPointer             = point;
    bool const overChild = mBounds.contains(point);
    if (Composite::content() != nullptr) {
        if (overChild != mChildHovered) {
            mChildHovered = overChild;
            Composite::content()->notifyHover(overChild);
        }
        Composite::content()->setPointer(point);
    }
    if (mManual) {
        return;
    }
    auto const now = std::chrono::steady_clock::now();
    if (!mVisible) {
        if (overChild && !mDisabled && !mSuppressed) {
            if (mOpenDelay <= 0.f) {
                showNow();
            } else if (!mOpenPending) {
                mOpenPending  = true;
                mOpenDeadline = now + toDuration(mOpenDelay);
            } else if (now >= mOpenDeadline) {
                showNow();
            }
        } else {
            mOpenPending = false;
            if (!overChild) {
                mSuppressed = false;
            }
        }
        return;
    }
    if (mHideAfter > 0.f && now - mShownAt >= toDuration(mHideAfter)) {
        hideNow();
        mSuppressed = true;
        return;
    }
    if (!overChild && !(mEnterable && (mBubble.contains(point) || mArrow.contains(point)))) {
        mSuppressed = false;
    }
}

bool Tooltip::press(Point point) {
    return Composite::content() != nullptr ? Composite::content()->press(point) : false;
}

void Tooltip::drag(Point point) {
    if (Composite::content() != nullptr) {
        Composite::content()->drag(point);
    }
}

void Tooltip::release() {
    if (Composite::content() != nullptr) {
        Composite::content()->release();
    }
}

void Tooltip::activate() {
    if (Composite::content() != nullptr) {
        Composite::content()->activate();
    }
}

void Tooltip::activateAt(Point point) {
    if (Composite::content() != nullptr) {
        Composite::content()->activateAt(point);
    }
}

bool Tooltip::focusable() const noexcept {
    return Composite::content() != nullptr && Composite::content()->focusable();
}

void Tooltip::setFocused(bool focused) {
    if (Composite::content() != nullptr) {
        Composite::content()->notifyFocus(focused);
    }
}

bool Tooltip::acceptsTextInput() const noexcept {
    return Composite::content() != nullptr && Composite::content()->acceptsTextInput();
}

void Tooltip::textInput(std::string_view text) {
    if (Composite::content() != nullptr) {
        Composite::content()->textInput(text);
    }
}

bool Tooltip::key(KeyStroke const& stroke) {
    return Composite::content() != nullptr && Composite::content()->key(stroke);
}

bool Tooltip::interactive() const noexcept {
    return Composite::content() != nullptr && Composite::content()->interactive();
}

} // namespace bul
