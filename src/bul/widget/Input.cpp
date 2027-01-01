#include "bul/Spec.h"

#include "bul/widget/Input.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "bul/Spec.h"
#include "bul/TextMetrics.h"
#include "bul/Theme.h"

#include "bul/widget/TextFlow.h"

namespace bul {

using namespace detail;

namespace {

constexpr float kBorder         = 1.f;
constexpr float kPadX           = 6.f;
constexpr float kPadY           = 4.f;
constexpr float kMinWidth       = 120.f;
constexpr float kFilePadX       = 6.f;
constexpr float kFileGap        = 6.f;
constexpr float kSelectionAlpha = 0.32f;

/// The part of a path after the last separator: what a file field displays.
[[nodiscard]] std::string fileNameOf(std::string const& path) {
    std::size_t const separator = path.find_last_of("\\/");
    return separator == std::string::npos ? path : path.substr(separator + 1);
}

} // namespace

Input::Input() = default;

Input::Input(std::string value) { mEdit.setText(std::move(value)); }

Input& Input::value(std::string text) {
    mFilePath.clear();
    mEdit.setText(std::move(text));
    return *this;
}

Input& Input::placeholder(std::string text) {
    mPlaceholder = std::move(text);
    return *this;
}

Input& Input::kind(Kind value) noexcept {
    mKind = value;
    return *this;
}

Input& Input::disabled(bool value) {
    mLocalDisabled = value;
    return *this;
}

Input& Input::invalid(bool value) {
    mLocalInvalid = value;
    return *this;
}

Input& Input::required(bool value) noexcept {
    mLocalRequired = value;
    return *this;
}

Input& Input::maxLength(std::size_t codePoints) noexcept {
    mEdit.setMaxLength(codePoints);
    return *this;
}

Input& Input::onChange(std::function<void(std::string const&)> callback) {
    mOnChange = std::move(callback);
    return *this;
}

Input& Input::onSubmit(std::function<void(std::string const&)> callback) {
    mOnSubmit = std::move(callback);
    return *this;
}

Input& Input::validator(std::function<bool(std::string const&)> check) {
    mValidator        = std::move(check);
    mValidationFailed = false; // the next edit decides; programmatic values are not judged
    return *this;
}

void Input::runValidation() {
    if (mValidator) {
        mValidationFailed = !mValidator(mEdit.text());
    }
}

Input& Input::onChoose(std::function<void(std::string const&)> callback) {
    mOnChoose = std::move(callback);
    return *this;
}

Input& Input::filePath(std::string path) {
    mFilePath = std::move(path);
    mEdit.setText(fileNameOf(mFilePath));
    return *this;
}

void Input::chooseFile(std::string_view path) {
    if (path.empty()) {
        return;
    }
    std::string const before = mEdit.text();
    mFilePath.assign(path);
    mEdit.setText(fileNameOf(mFilePath));
    notifyChanged(before);
    if (mOnChoose) {
        mOnChoose(mFilePath);
    }
}

Input& Input::chooseText(std::string text) {
    mChooseText = std::move(text);
    return *this;
}

Input& Input::emptyFileText(std::string text) {
    mEmptyFileText = std::move(text);
    return *this;
}

Input::Metrics Input::metrics(Theme const& theme) const noexcept {
    float const padX = theme.padding ? theme.padding->horizontal() / 2.f : kPadX;
    float const padY = theme.padding ? theme.padding->vertical() / 2.f : kPadY;
    return {padX, padY, theme.fontScale};
}

Rect Input::textArea(Metrics const& metrics) const noexcept {
    return {
        mBounds.x + kBorder + metrics.padX,
        mBounds.y + kBorder + metrics.padY,
        std::max(mBounds.width - 2.f * kBorder - 2.f * metrics.padX, 0.f),
        std::max(mBounds.height - 2.f * kBorder - 2.f * metrics.padY, 0.f)
    };
}

Size Input::measureContent(float availableWidth, Theme const& theme, Canvas const& canvas) const {
    Metrics const metrics = this->metrics(theme);
    float const   height  = canvas.lineHeight(metrics.scale) + 2.f * metrics.padY + 2.f * kBorder;

    float contentWidth = 0.f;
    if (mKind == Kind::File) {
        float const      segment = canvas.textWidth(mChooseText, metrics.scale) + 2.f * kFilePadX;
        std::string_view shown   = mEdit.empty() ? std::string_view{mEmptyFileText} : std::string_view{mEdit.text()};
        contentWidth             = segment + kFileGap + frameWidth(buildFrame(canvas, metrics.scale, shown));
    } else {
        // Only the placeholder shapes the desired width: the value is clipped and
        // scrolled inside the box, so letting it grow the measurement would make
        // the whole window (and every row above it) jump while the user types.
        contentWidth = frameWidth(buildFrame(canvas, metrics.scale, mPlaceholder)) + 4.f;
    }

    float width = std::max(contentWidth + 2.f * metrics.padX + 2.f * kBorder, kMinWidth);
    if (availableWidth > 0.f) {
        width = std::min(width, availableWidth);
    }
    return {width + mMargin.horizontal(), height + mMargin.vertical()};
}

void Input::layout(Rect const& outer, Theme const& theme, Canvas const& canvas) {
    Widget::layout(outer, theme, canvas);
    if (!mPendingClick) {
        return;
    }
    mPendingClick = false;
    if (mKind == Kind::File || disabled()) {
        return;
    }
    Metrics const    metrics = this->metrics(theme);
    Rect const       area    = textArea(metrics);
    TextLayout const layout  = textLayout(canvas, theme, area);
    mEdit.setCaret(caretAt(mPendingClickX, layout, area));
}

Input::TextLayout Input::textLayout(Canvas const& canvas, Theme const& theme, Rect const& area) const {
    Metrics const metrics = this->metrics(theme);
    TextLayout    out;
    out.display = mKind == Kind::Password ? mEdit.masked() : mEdit.text();

    // All positions come from one per-code-point table: the engine under-reports
    // wide (unicode) glyphs, so a plain string measurement would put the caret
    // and the window left of the characters actually drawn.
    GlyphFrame frame = buildFrame(canvas, metrics.scale, out.display);
    out.offsets      = std::move(frame.offsets);
    out.prefix       = std::move(frame.prefix);

    std::size_t const count = out.offsets.size() - 1;
    out.caret               = std::min(mEdit.codePointIndexOf(mEdit.caret()), count);
    out.selectionBegin      = std::min(mEdit.codePointIndexOf(mEdit.selectionBegin()), count);
    out.selectionEnd        = std::min(mEdit.codePointIndexOf(mEdit.selectionEnd()), count);

    // One pixel stays free so the caret at the end of the text stays visible.
    float const room   = std::max(area.width - 1.f, 0.f);
    float const caretX = out.prefix[out.caret];
    if (mFocused && caretX > room) {
        out.scroll = caretX - room;
    }
    return out;
}

std::size_t Input::caretAt(float pointerX, TextLayout const& layout, Rect const& area) const {
    float const local = pointerX - area.x + layout.scroll;

    std::size_t       best         = 0;
    float             bestDistance = std::abs(local);
    std::size_t const count        = layout.offsets.size() - 1;
    for (std::size_t index = 0; index < count; ++index) {
        float const x        = layout.prefix[index + 1];
        float const distance = std::abs(x - local);
        if (distance < bestDistance) {
            bestDistance = distance;
            best         = index + 1;
        }
        if (x >= local) {
            break;
        }
    }
    return mEdit.offsetOfCodePoint(best);
}

void Input::paintContent(Canvas& canvas, Theme const& theme) const {
    Metrics const metrics = this->metrics(theme);
    float const   fade    = disabled() ? 0.5f : 1.f;

    Rgba border{};
    if (invalid()) {
        border = theme.invalid;
    } else if (mFocused) {
        border = theme.accent;
    } else {
        border = theme.inputBorder;
    }
    // The style layer wins over the field's own surfaces.
    if (theme.border) {
        border = *theme.border;
    }
    bool const  lit     = mHovered && !disabled();
    Rgba        surface = theme.background.value_or(lit ? theme.inputHover : theme.input);
    float const radius  = theme.borderRadius;
    Widget::paintBox(canvas, mBounds, radius, surface, fade, theme.borderWidth.value_or(kBorder));
    if (mKind == Kind::File) {
        paintFile(canvas, theme, metrics, fade);
    } else {
        paintText(canvas, theme, metrics, fade);
    }
    Widget::paintBorder(canvas, mBounds, radius, border, theme.borderWidth.value_or(kBorder), fade);
}

void Input::paintText(Canvas& canvas, Theme const& theme, Metrics const& metrics, float fade) const {
    Rect const       area       = textArea(metrics);
    float const      lineHeight = canvas.lineHeight(metrics.scale);
    float const      textY      = area.y + (area.height - lineHeight) / 2.f;
    TextLayout const layout     = textLayout(canvas, theme, area);

    if (layout.display.empty()) {
        if (!mPlaceholder.empty()) {
            drawFittedText(
                canvas,
                mPlaceholder,
                {area.x, textY},
                area.width,
                metrics.scale,
                theme.textMuted.withAlpha(fade)
            );
        }
    } else if (!mFocused) {
        // Not editing: the value is a preview, so an overlong one is cut with an
        // ellipsis instead of silently hiding where the text continues.
        drawFittedText(canvas, layout.display, {area.x, textY}, area.width, metrics.scale, theme.text.withAlpha(fade));
    } else {
        if (layout.selectionBegin != layout.selectionEnd) {
            float const beginX = layout.prefix[layout.selectionBegin] - layout.scroll;
            float const endX   = layout.prefix[layout.selectionEnd] - layout.scroll;
            float const left   = std::clamp(area.x + beginX, area.x, area.right());
            float const right  = std::clamp(area.x + endX, area.x, area.right());
            if (right > left) {
                canvas.fill({left, textY, right - left, lineHeight}, theme.accent, kSelectionAlpha);
            }
        }

        // Only the code points that fully fit inside the box are drawn: the
        // canvas has no clip rectangle, so the cut is made here, on the same
        // table that drives the caret.
        float const room  = std::max(area.width - 1.f, 0.f);
        std::size_t start = 0;
        while (start + 1 < layout.offsets.size() && layout.prefix[start] < layout.scroll) {
            ++start;
        }
        std::size_t end = start;
        while (end + 1 < layout.offsets.size() && layout.prefix[end + 1] - layout.scroll <= room) {
            ++end;
        }
        drawFragment(
            canvas,
            layout.display,
            layout.offsets,
            layout.prefix,
            start,
            end,
            {area.x - layout.scroll, textY},
            metrics.scale,
            theme.text.withAlpha(fade)
        );
    }

    if (mFocused && !disabled()) {
        float const caretX     = layout.prefix[std::min(layout.caret, layout.prefix.size() - 1)] - layout.scroll;
        float const caretRight = std::max(area.right() - 1.f, area.x);
        canvas.fill({std::clamp(area.x + caretX, area.x, caretRight), textY, 1.f, lineHeight}, theme.text, fade);
    }
}

void Input::paintFile(Canvas& canvas, Theme const& theme, Metrics const& metrics, float fade) const {
    Rect const  box        = mBounds.inset(kBorder);
    float const lineHeight = canvas.lineHeight(metrics.scale);

    float const segmentWidth =
        std::min(canvas.textWidth(mChooseText, metrics.scale) + 2.f * kFilePadX, std::max(box.width - 2.f, 0.f));
    Rect const segment{box.x + 1.f, box.y + 1.f, segmentWidth, std::max(box.height - 2.f, 0.f)};

    canvas.fill(segment, (mHovered && !disabled()) ? theme.buttonHover : theme.button, fade);
    canvas.outline(segment, theme.inputBorder.withAlpha(fade), kBorder);
    canvas.text(
        mChooseText,
        {segment.x, segment.y + (segment.height - lineHeight) / 2.f},
        segment.width,
        theme.text.withAlpha(fade),
        metrics.scale,
        Align::Center
    );

    float const      labelX     = segment.right() + kFileGap;
    float const      labelWidth = std::max(box.right() - labelX - 4.f, 0.f);
    bool const       empty      = mEdit.empty();
    std::string_view label      = empty ? std::string_view{mEmptyFileText} : std::string_view{mEdit.text()};
    drawFittedText(
        canvas,
        label,
        {labelX, box.y + (box.height - lineHeight) / 2.f},
        labelWidth,
        metrics.scale,
        (empty ? theme.textMuted : theme.text).withAlpha(fade)
    );
}

void Input::activate() {
    // A file input is picked by the host (`wantsFilePicker`), not by the widget:
    // the widget has no way to show a dialog and stays free of the platform.
    if (disabled() || mKind == Kind::File) {
        return;
    }
    mEdit.moveEnd();
}

void Input::activateAt(Point point) {
    if (disabled() || mKind == Kind::File) {
        return;
    }
    // The click position is turned into a caret once text metrics are available
    // again, i.e. during the next layout pass of the same frame.
    mPendingClick  = true;
    mPendingClickX = point.x;
}

void Input::setFocused(bool focused) {
    if (mFocused == focused) {
        return;
    }
    mFocused = focused;
    if (focused && !mEdit.empty()) {
        mEdit.moveEnd();
    }
}

bool Input::key(KeyStroke const& stroke) {
    if (!acceptsTextInput()) {
        return false;
    }
    std::string const before = mEdit.text();

    switch (stroke.key) {
    case Key::Backspace:
        mEdit.eraseBackward();
        notifyChanged(before);
        return true;
    case Key::Delete:
        mEdit.eraseForward();
        notifyChanged(before);
        return true;
    case Key::Left:
        stroke.shift ? mEdit.extendCaret(-1) : mEdit.moveCaret(-1);
        return true;
    case Key::Right:
        stroke.shift ? mEdit.extendCaret(1) : mEdit.moveCaret(1);
        return true;
    case Key::Home:
        if (stroke.shift) {
            mEdit.selectTo(0);
        } else {
            mEdit.moveHome();
        }
        return true;
    case Key::End:
        if (stroke.shift) {
            mEdit.selectTo(mEdit.text().size());
        } else {
            mEdit.moveEnd();
        }
        return true;
    case Key::A:
        if (stroke.ctrl) {
            mEdit.selectAll();
            return true;
        }
        return false;
    case Key::Enter:
        if (mOnSubmit) {
            mOnSubmit(mEdit.text());
        }
        return true;
    default:
        return false;
    }
}

void Input::textInput(std::string_view text) {
    if (!acceptsTextInput()) {
        return;
    }
    std::string const before = mEdit.text();
    mEdit.insert(text);
    notifyChanged(before);
}

std::string Input::selectedText() const { return mEdit.selectedText(); }

void Input::notifyChanged(std::string const& previous) {
    if (mEdit.text() == previous) {
        return;
    }
    // The validator sees every user edit, before the change callback, so a
    // consumer reading `invalid()` inside it already sees the new verdict.
    runValidation();
    if (mOnChange) {
        mOnChange(mEdit.text());
    }
}


Input& Input::apply(spec::Input const& node) {
    placeholder(node.placeholder);
    kind(node.kind);
    disabled(node.disabled);
    invalid(node.invalid);
    required(node.required);
    if (node.maxLength > 0) {
        maxLength(node.maxLength);
    }
    if (!node.filePath.empty()) {
        filePath(node.filePath);
    }
    if (!node.chooseText.empty()) {
        chooseText(node.chooseText);
    }
    if (!node.emptyFileText.empty()) {
        emptyFileText(node.emptyFileText);
    }
    if (node.validator) {
        validator(node.validator);
    }
    if (node.onChoose) {
        onChoose(node.onChoose);
    }
    if (node.onChange) {
        onChange(node.onChange);
    }
    if (node.onSubmit) {
        onSubmit(node.onSubmit);
    }
    return *this;
}
} // namespace bul
