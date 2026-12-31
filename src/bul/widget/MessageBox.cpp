#include "bul/widget/MessageBox.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "bul/Theme.h"

namespace bul {

namespace {

constexpr float kPadX          = 18.f;
constexpr float kPadY          = 16.f;
constexpr float kTitleGap      = 14.f;
constexpr float kIconSize      = 20.f;
constexpr float kIconGap       = 10.f;
constexpr float kInputGap      = 10.f;
constexpr float kInputPad      = 6.f;
constexpr float kErrorGap      = 4.f;
constexpr float kButtonGap     = 18.f;
constexpr float kButtonSpacing = 10.f;
constexpr float kButtonHeight  = 24.f;
constexpr float kButtonPadX    = 14.f;
constexpr float kMinWidth      = 240.f;
constexpr float kMaxWidth      = 360.f;
constexpr float kCloseSize     = 12.f;

[[nodiscard]] Rgba typeColor(MessageBoxType type) {
    switch (type) {
    case MessageBoxType::Success:
        return Rgba::fromRgb(0x67C23A);
    case MessageBoxType::Info:
        return Rgba::fromRgb(0x909399);
    case MessageBoxType::Warning:
        return Rgba::fromRgb(0xE6A23C);
    case MessageBoxType::Error:
        return Rgba::fromRgb(0xF56C6C);
    case MessageBoxType::None:
    default:
        return Rgba{};
    }
}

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

[[nodiscard]] std::size_t previousCodePoint(std::string_view text, std::size_t index) noexcept {
    if (index == 0 || index > text.size()) {
        return 0;
    }
    std::size_t start = index - 1;
    while (start > 0 && (static_cast<unsigned char>(text[start]) & 0xC0u) == 0x80u) {
        --start;
    }
    return start;
}

void fillCircle(Canvas& canvas, Point const& topLeft, float diameter, Rgba color) {
    int const   size   = static_cast<int>(std::round(diameter));
    float const radius = diameter / 2.f;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float const dx = static_cast<float>(x) + 0.5f - radius;
            float const dy = static_cast<float>(y) + 0.5f - radius;
            if (dx * dx + dy * dy > radius * radius) {
                continue;
            }
            canvas.fill({topLeft.x + static_cast<float>(x), topLeft.y + static_cast<float>(y), 1.f, 1.f}, color, 1.f);
        }
    }
}

void drawStroke(Canvas& canvas, Point a, Point b, float thickness, Rgba color) {
    float const dx    = b.x - a.x;
    float const dy    = b.y - a.y;
    int const   steps = std::max(1, static_cast<int>(std::ceil(std::max(std::abs(dx), std::abs(dy)))));
    for (int i = 0; i <= steps; ++i) {
        float const t = static_cast<float>(i) / static_cast<float>(steps);
        float const x = a.x + dx * t;
        float const y = a.y + dy * t;
        canvas.fill({x - thickness / 2.f, y - thickness / 2.f, thickness, thickness}, color, 1.f);
    }
}

/// Greedy word wrap: words break at spaces, a word longer than a line is cut on
/// a code point boundary (so CJK text, which has no spaces, still wraps).
std::vector<std::string> wrapText(Canvas const& canvas, std::string_view text, float maxWidth, float scale) {
    std::vector<std::string> lines;
    std::vector<std::string> words;
    std::string              word;

    auto const splitLongWord = [&](std::string& target, std::string const& source) {
        std::string chunk;
        for (std::size_t i = 0; i < source.size();) {
            std::size_t const next = nextCodePoint(source, i);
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
        target = std::move(chunk);
    };

    auto const flushWord = [&]() {
        if (word.empty()) {
            return;
        }
        words.push_back(std::move(word));
        word.clear();
    };

    // Collect paragraphs first so explicit newlines always start a new line.
    std::size_t start = 0;
    for (;;) {
        std::size_t end = text.find('\n', start);
        if (end == std::string_view::npos) {
            end = text.size();
        }
        std::string_view const paragraph = text.substr(start, end - start);

        words.clear();
        word.clear();
        for (std::size_t i = 0; i < paragraph.size();) {
            std::size_t const next = nextCodePoint(paragraph, i);
            if (next - i == 1 && paragraph[i] == ' ') {
                flushWord();
            } else {
                word.append(paragraph, i, next - i);
            }
            i = next;
        }
        flushWord();

        std::string line;
        for (std::string const& token : words) {
            if (line.empty()) {
                if (canvas.textWidth(token, scale) <= maxWidth) {
                    line = token;
                } else {
                    splitLongWord(line, token);
                    if (!line.empty()) {
                        lines.push_back(line);
                        line.clear();
                    }
                }
                continue;
            }
            std::string candidate = line + " " + token;
            if (canvas.textWidth(candidate, scale) <= maxWidth) {
                line = std::move(candidate);
            } else {
                lines.push_back(line);
                line.clear();
                if (canvas.textWidth(token, scale) <= maxWidth) {
                    line = token;
                } else {
                    splitLongWord(line, token);
                }
            }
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

} // namespace

MessageBox::MessageBox(MessageBoxOptions options) : mOptions(std::move(options)) {
    if (mOptions.showInput) {
        mInput  = mOptions.inputValue;
        mCursor = mInput.size();
    } else {
        mInput.clear();
        mCursor = 0;
    }
}

void MessageBox::requestAction(MessageBoxAction action) noexcept {
    int       expected = 0;
    int const code     = static_cast<int>(action) + 1;
    mPending.compare_exchange_strong(expected, code);
}

bool MessageBox::takeAction(MessageBoxAction& action) noexcept {
    int const code = mPending.exchange(0);
    if (code <= 0) {
        return false;
    }
    action = static_cast<MessageBoxAction>(code - 1);
    return true;
}

MessageBoxAction MessageBox::dismissAction() const noexcept {
    if (mOptions.showCancelButton && !mOptions.distinguishCancelAndClose) {
        return MessageBoxAction::Cancel;
    }
    return MessageBoxAction::Close;
}

void MessageBox::updateValidation() {
    if (!mOptions.showInput || !mOptions.inputValidator || (!mEditing && !mValidationAttempted)) {
        mInvalid = false;
        return;
    }
    mInvalid = !mOptions.inputValidator(mInput);
}

bool MessageBox::confirm() noexcept {
    mValidationAttempted = true;
    updateValidation();
    if (mInvalid) {
        return false;
    }
    requestAction(MessageBoxAction::Confirm);
    return true;
}

Size MessageBox::measureContent(float, Theme const&, Canvas const&) const { return {0.f, 0.f}; }

void MessageBox::layout(Rect const& outer, Theme const& theme, Canvas const& canvas) {
    Widget::layout(outer, theme, canvas);
    relayout(theme, canvas);
}

void MessageBox::relayout(Theme const& theme, Canvas const& canvas) {
    mTitleScale = theme.fontScale * 1.35f;
    mLineHeight = canvas.lineHeight(theme.fontScale);
    float const screenW = mBounds.width;
    float const screenH = mBounds.height;

    float const titleH = canvas.lineHeight(mTitleScale);
    mTitleWidth        = mOptions.title.empty() ? 0.f : canvas.textWidth(mOptions.title, mTitleScale);
    bool const  hasIcon = mOptions.type != MessageBoxType::None;
    float const icon    = hasIcon ? kIconSize : 0.f;
    float const iconGap = hasIcon ? kIconGap : 0.f;
    float const inputH  = mLineHeight + 2.f * kInputPad;
    float const errorH  = (mOptions.showInput && mOptions.inputValidator) ? kErrorGap + mLineHeight : 0.f;
    float const cancelW = mOptions.showCancelButton
                              ? std::max(48.f, canvas.textWidth(mOptions.cancelButtonText, theme.fontScale) + 2.f * kButtonPadX)
                              : 0.f;
    float const confirmW =
        mOptions.showConfirmButton
            ? std::max(48.f, canvas.textWidth(mOptions.confirmButtonText, theme.fontScale) + 2.f * kButtonPadX)
            : 0.f;
    float const bothW    = cancelW > 0.f && confirmW > 0.f ? kButtonSpacing : 0.f;
    float const buttonsW = cancelW + bothW + confirmW;

    float const maxDialogW = std::min(screenW * 0.8f, kMaxWidth);
    float const maxContent = std::max(maxDialogW - 2.f * kPadX, 60.f);
    float const messageW   = mOptions.message.empty() ? 0.f : canvas.textWidth(mOptions.message, theme.fontScale);
    mHasMessage            = !mOptions.message.empty();
    mHasButtons            = cancelW > 0.f || confirmW > 0.f;

    float const desired = std::max({
        mTitleWidth + (mOptions.showClose ? 20.f : 0.f),
        messageW + icon + iconGap,
        buttonsW,
        mOptions.showInput ? 220.f : 0.f,
    });
    float width = std::clamp(desired + 2.f * kPadX, kMinWidth, maxDialogW);
    width       = std::min(width, std::max(screenW - 16.f, 120.f));
    float const contentW = width - 2.f * kPadX;
    mMessageTextWidth    = std::max(contentW - icon - iconGap, 40.f);
    mMessageLines.clear();
    if (mHasMessage) {
        mMessageLines = wrapText(canvas, mOptions.message, mMessageTextWidth, theme.fontScale);
    }
    float const messageH =
        mMessageLines.empty() ? 0.f : static_cast<float>(mMessageLines.size()) * mLineHeight;

    float height = kPadY + (mOptions.title.empty() ? 0.f : titleH)
                 + (mHasMessage ? (mOptions.title.empty() ? 0.f : kTitleGap) + messageH : 0.f)
                 + (mOptions.showInput ? kInputGap + inputH + errorH : 0.f)
                 + (mHasButtons ? kButtonGap + kButtonHeight : 0.f) + kPadY;
    (void)maxContent;
    (void)screenH;
    mDialog = Rect::fromCenterSize({screenW / 2.f, screenH / 2.f}, width, height);

    float y = mDialog.y + kPadY;
    if (!mOptions.title.empty()) {
        y += titleH;
    }
    if (mOptions.showClose) {
        mCloseRect = {
            mDialog.right() - kPadX - kCloseSize,
            mDialog.y + kPadY + (titleH - kCloseSize) / 2.f,
            kCloseSize,
            kCloseSize,
        };
    } else {
        mCloseRect = {};
    }
    mIconRect  = {};
    mInputRect = {};
    if (mHasMessage) {
        y += mOptions.title.empty() ? 0.f : kTitleGap;
        mMessageStartY = y;
        if (hasIcon) {
            mIconRect      = {mDialog.x + kPadX, y + std::max((mLineHeight - kIconSize) / 2.f, 0.f), kIconSize, kIconSize};
            mMessageTextX  = mDialog.x + kPadX + kIconSize + kIconGap;
        } else {
            mMessageTextX = mDialog.x + kPadX;
        }
        y += messageH;
    }
    if (mOptions.showInput) {
        y += kInputGap;
        mInputRect   = {mDialog.x + kPadX, y, contentW, inputH};
        y           += inputH;
        mInputErrorY = y + kErrorGap;
        y           += errorH;
    } else {
        mInputErrorY = 0.f;
    }
    mCancelRect  = {};
    mConfirmRect = {};
    if (mHasButtons) {
        y += kButtonGap;
        float bx = mOptions.center ? mDialog.x + kPadX + (contentW - buttonsW) / 2.f
                                   : mDialog.right() - kPadX - buttonsW;
        if (mOptions.showCancelButton) {
            mCancelRect = {bx, y, cancelW, kButtonHeight};
            bx += cancelW + bothW;
        }
        if (mOptions.showConfirmButton) {
            mConfirmRect = {bx, y, confirmW, kButtonHeight};
        }
    }
}

void MessageBox::paintContent(Canvas& canvas, Theme const& theme) const {
    // The dim layer over everything the window drew.
    canvas.fill(mBounds, Rgba{0.f, 0.f, 0.f, 1.f}, theme.scrim);

    Rgba surface = theme.panel;
    Rgba border  = theme.panelBorder;
    if (theme.background) {
        surface = *theme.background;
    }
    if (theme.border) {
        border = *theme.border;
    }
    Widget::paintBox(canvas, mDialog, theme.borderRadius, surface, 1.f, 1.f);
    Widget::paintBorder(canvas, mDialog, theme.borderRadius, border, 1.f, 1.f);

    float const scale      = theme.fontScale;
    float const lineHeight = mLineHeight;
    float const contentW   = mDialog.width - 2.f * kPadX;

    if (!mOptions.title.empty()) {
        float tx = mDialog.x + kPadX;
        if (mOptions.center) {
            tx += (contentW - mTitleWidth) / 2.f;
        }
        canvas.text(mOptions.title, {tx, mDialog.y + kPadY}, 0.f, theme.text, mTitleScale, Align::Left);
    }

    if (mOptions.showClose) {
        bool const hot = mCloseRect.contains(mPointer);
        Rgba const ink = hot ? theme.accent : theme.textMuted;
        Point const c{mCloseRect.x + mCloseRect.width / 2.f, mCloseRect.y + mCloseRect.height / 2.f};
        float const r = mCloseRect.width * 0.32f;
        drawStroke(canvas, {c.x - r, c.y - r}, {c.x + r, c.y + r}, 1.5f, ink);
        drawStroke(canvas, {c.x + r, c.y - r}, {c.x - r, c.y + r}, 1.5f, ink);
    }

    if (mOptions.type != MessageBoxType::None) {
        Rgba const  color = typeColor(mOptions.type);
        float const cx    = mIconRect.x + mIconRect.width / 2.f;
        float const cy    = mIconRect.y + mIconRect.height / 2.f;
        fillCircle(canvas, {cx - kIconSize / 2.f, cy - kIconSize / 2.f}, kIconSize, color);
        Rgba const ink{1.f, 1.f, 1.f, 1.f};
        switch (mOptions.type) {
        case MessageBoxType::Warning:
            canvas.fill({cx - 1.f, cy - 6.f, 2.f, 7.f}, ink, 1.f);
            canvas.fill({cx - 1.f, cy + 3.f, 2.f, 2.f}, ink, 1.f);
            break;
        case MessageBoxType::Info:
            canvas.fill({cx - 1.f, cy - 6.f, 2.f, 2.f}, ink, 1.f);
            canvas.fill({cx - 1.f, cy - 3.f, 2.f, 8.f}, ink, 1.f);
            break;
        case MessageBoxType::Success:
            drawStroke(canvas, {cx - 4.f, cy}, {cx - 1.f, cy + 3.f}, 2.f, ink);
            drawStroke(canvas, {cx - 1.f, cy + 3.f}, {cx + 4.f, cy - 4.f}, 2.f, ink);
            break;
        case MessageBoxType::Error:
            drawStroke(canvas, {cx - 3.5f, cy - 3.5f}, {cx + 3.5f, cy + 3.5f}, 2.f, ink);
            drawStroke(canvas, {cx + 3.5f, cy - 3.5f}, {cx - 3.5f, cy + 3.5f}, 2.f, ink);
            break;
        case MessageBoxType::None:
        default:
            break;
        }
    }

    for (std::size_t i = 0; i < mMessageLines.size(); ++i) {
        float x = mMessageTextX;
        if (mOptions.center) {
            x += (mMessageTextWidth - canvas.textWidth(mMessageLines[i], scale)) / 2.f;
        }
        canvas.text(
            mMessageLines[i],
            {x, mMessageStartY + static_cast<float>(i) * lineHeight},
            0.f,
            theme.text,
            scale,
            Align::Left
        );
    }

    if (mOptions.showInput) {
        Rgba const edge = mInvalid ? theme.invalid : (mEditing ? theme.accent : theme.inputBorder);
        Widget::paintBox(canvas, mInputRect, theme.borderRadius, theme.input, 1.f, 1.f);
        Widget::paintBorder(canvas, mInputRect, theme.borderRadius, edge, 1.f, 1.f);
        float const textY = mInputRect.y + (mInputRect.height - lineHeight) / 2.f;
        float const textX = mInputRect.x + kInputPad;
        if (!mInput.empty()) {
            canvas.text(mInput, {textX, textY}, 0.f, theme.text, scale, Align::Left);
        } else if (!mOptions.inputPlaceholder.empty()) {
            canvas.text(mOptions.inputPlaceholder, {textX, textY}, 0.f, theme.textMuted, scale, Align::Left);
        }
        if (mEditing) {
            float const caretX = textX + canvas.textWidth(std::string_view{mInput}.substr(0, mCursor), scale) + 1.f;
            canvas.fill({caretX, textY, 1.f, lineHeight}, theme.text, 1.f);
        }
        if (mInvalid) {
            canvas.text(
                mOptions.inputErrorMessage,
                {mDialog.x + kPadX, mInputErrorY},
                contentW,
                theme.destructive,
                scale,
                mOptions.center ? Align::Center : Align::Left
            );
        }
    }

    auto drawButton = [&](Rect const& rect, std::string const& label, bool primary) {
        if (rect.width <= 0.f || rect.height <= 0.f) {
            return;
        }
        bool const hot     = rect.contains(mPointer);
        Rgba const fill    = primary ? (hot ? theme.primaryHover : theme.primary) : (hot ? theme.buttonHover : theme.button);
        Rgba const edge    = primary ? fill : theme.panelBorder;
        Rgba const ink     = primary ? theme.primaryText : theme.text;
        Widget::paintBox(canvas, rect, theme.borderRadius, fill, 1.f, 1.f);
        Widget::paintBorder(canvas, rect, theme.borderRadius, edge, 1.f, 1.f);
        canvas.text(
            label,
            {rect.x, rect.y + (rect.height - lineHeight) / 2.f},
            rect.width,
            ink,
            scale,
            Align::Center
        );
    };
    if (mOptions.showCancelButton) {
        drawButton(mCancelRect, mOptions.cancelButtonText, false);
    }
    if (mOptions.showConfirmButton) {
        drawButton(mConfirmRect, mOptions.confirmButtonText, true);
    }
}

void MessageBox::insertText(std::string_view text) {
    std::string clean;
    for (char const c : text) {
        if (static_cast<unsigned char>(c) >= 0x20u) {
            clean += c;
        }
    }
    if (clean.empty()) {
        return;
    }
    mInput.insert(mCursor, clean);
    mCursor += clean.size();
    updateValidation();
}

void MessageBox::deleteAtCursor(int direction) {
    if (direction < 0) {
        if (mCursor == 0) {
            return;
        }
        std::size_t const start = previousCodePoint(mInput, mCursor);
        mInput.erase(start, mCursor - start);
        mCursor = start;
    } else {
        if (mCursor >= mInput.size()) {
            return;
        }
        std::size_t const end = nextCodePoint(mInput, mCursor);
        mInput.erase(mCursor, end - mCursor);
    }
    updateValidation();
}

void MessageBox::moveCursor(int direction) {
    if (direction < 0) {
        mCursor = previousCodePoint(mInput, mCursor);
    } else {
        mCursor = nextCodePoint(mInput, mCursor);
    }
}

void MessageBox::textInput(std::string_view text) {
    if (!mEditing || !mOptions.showInput) {
        return;
    }
    insertText(text);
}

bool MessageBox::key(KeyStroke const& stroke) {
    if (stroke.ctrl) {
        return false;
    }
    switch (stroke.key) {
    case Key::Escape:
        if (mOptions.closeOnPressEscape) {
            requestAction(dismissAction());
        }
        return true;
    case Key::Enter:
        if (mOptions.showInput) {
            mEditing = true; // a failed validation keeps the field editable
        }
        (void)confirm();
        return true;
    case Key::Tab:
        return true;
    case Key::Backspace:
        if (mEditing) {
            deleteAtCursor(-1);
            return true;
        }
        return false;
    case Key::Delete:
        if (mEditing) {
            deleteAtCursor(1);
            return true;
        }
        return false;
    case Key::Left:
        if (mEditing) {
            moveCursor(-1);
            return true;
        }
        return false;
    case Key::Right:
        if (mEditing) {
            moveCursor(1);
            return true;
        }
        return false;
    case Key::Home:
        if (mEditing) {
            mCursor = 0;
            return true;
        }
        return false;
    case Key::End:
        if (mEditing) {
            mCursor = mInput.size();
            return true;
        }
        return false;
    default:
        return false;
    }
}

bool MessageBox::press(Point point) {
    if (mOptions.showClose && mCloseRect.contains(point)) {
        requestAction(dismissAction());
        return true;
    }
    if (mOptions.showInput && mInputRect.contains(point)) {
        mEditing = true;
        mCursor  = mInput.size();
        updateValidation();
        return true;
    }
    if (mOptions.showCancelButton && mCancelRect.contains(point)) {
        mEditing = false;
        requestAction(MessageBoxAction::Cancel);
        return true;
    }
    if (mOptions.showConfirmButton && mConfirmRect.contains(point)) {
        if (mOptions.showInput) {
            // A failed validation keeps the field editable.
            mEditing = true;
        }
        (void)confirm();
        return true;
    }
    if (!mDialog.contains(point)) {
        mEditing = false;
        if (mOptions.closeOnClickModal) {
            requestAction(dismissAction());
        }
    } else {
        mEditing = false;
    }
    return true;
}

} // namespace bul
