#pragma once

#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "bul/Color.h"
#include "bul/widget/Widget.h"

namespace bul::spec {
struct ColorPicker;
}

namespace bul {

/// A colour picker: a trigger swatch with a chevron that opens a panel holding
/// a saturation/value square, a hue strip, an optional alpha strip, the
/// current colour as editable hex text, predefine swatches and Clear / OK
/// actions.
///
/// The panel is an overlay, like `Select`'s popup: it is painted above the tree
/// and claims the pointer while open, so an outside click closes it instead of
/// activating the control behind it.
class BUL_API ColorPicker : public Widget {
public:
    enum class Size { Medium, Small, Mini };
    enum class Format { Hex, Rgb, Hsl, Hsv };

    explicit ColorPicker(Rgba value = Rgba::fromRgb(0x409EFF));

    static constexpr std::string_view kTypeName{"ColorPicker"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    /// The bound colour. A programmatic write does not fire `onChange`.
    ColorPicker&       value(Rgba color);
    [[nodiscard]] Rgba value() const noexcept { return mValue; }

    /// Clears the bound colour (it becomes transparent black) and fires
    /// `onChange` unless disabled.
    ColorPicker&       clear();
    [[nodiscard]] bool empty() const noexcept { return mEmpty; }

    ColorPicker&       disabled(bool value);
    [[nodiscard]] bool disabled() const noexcept { return mLocalDisabled || mState.disabled; }

    ColorPicker&       size(Size value) noexcept;
    [[nodiscard]] Size size() const noexcept { return mSize; }

    ColorPicker&       showAlpha(bool value) noexcept;
    [[nodiscard]] bool showAlpha() const noexcept { return mShowAlpha; }

    ColorPicker&         colorFormat(Format value) noexcept;
    [[nodiscard]] Format colorFormat() const noexcept { return mFormat; }

    /// Swatches shown at the top of the panel; clicking one makes it the active
    /// colour.
    ColorPicker&                           predefine(std::vector<Rgba> colors);
    [[nodiscard]] std::vector<Rgba> const& predefine() const noexcept { return mPredefine; }

    /// Fires when the bound value changes: OK, Clear, or a predefine commit.
    ColorPicker& onChange(std::function<void(Rgba)> callback);
    /// Fires whenever the colour shown in the panel changes while dragging.
    ColorPicker& onActiveChange(std::function<void(Rgba)> callback);

    ColorPicker&       open(bool value);
    [[nodiscard]] bool open() const noexcept { return mOpen; }

    /// The bound colour as text in `colorFormat` (empty when cleared).
    [[nodiscard]] std::string valueText() const;

    ColorPicker& clearText(std::string text);
    ColorPicker& confirmText(std::string text);

    static constexpr std::string_view kClearLabel{"Clear"};
    static constexpr std::string_view kConfirmLabel{"OK"};

    /// Applies a spec node; the spec layer calls this so the mapping lives here.
    ColorPicker& apply(spec::ColorPicker const& node);

    [[nodiscard]] bul::Size measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void                    layout(Rect const& outer, Theme const&, Canvas const&) override;
    void                    paintContent(Canvas&, Theme const&) const override;
    void                    setHovered(bool hovered) override { mHovered = hovered; }
    void                    setPointer(Point point) override { mPointer = point; }
    void                    activate() override;
    void                    activateAt(Point point) override;
    [[nodiscard]] bool      interactive() const noexcept override { return !disabled(); }
    [[nodiscard]] bool      focusable() const noexcept override { return !disabled(); }
    void                    setFocused(bool focused) override { mFocused = focused; }
    [[nodiscard]] bool      acceptsTextInput() const noexcept override { return mOpen && mEditing; }
    void                    textInput(std::string_view text) override;
    bool                    key(KeyStroke const& stroke) override;
    [[nodiscard]] bool      press(Point point) override;
    void                    drag(Point point) override;
    void                    release() override;
    void                    setControlState(ControlState const& state) override { mState = state; }

    void                  collectOverlays(std::vector<Widget*>& out) override;
    void                  paintOverlayContent(Canvas&, Theme const&) const override;
    [[nodiscard]] Widget* overlayHitTest(Point point) override;
    void                  dismissOverlay() override;

private:
    enum class Drag { None, SaturationValue, Hue, Alpha };

    struct Panel {
        Rect        sv{};
        Rect        hue{};
        Rect        alpha{};
        Rect        field{};
        Rect        clear{};
        Rect        confirm{};
        Rect        swatches{};
        std::size_t columns{1};
        float       swatch{};
        float       swatchGap{};
        float       rowHeight{};
    };

    void                      buildPanel(Theme const& theme, Canvas const& canvas);
    [[nodiscard]] float       triggerSide() const noexcept;
    void                      syncActiveFromValue();
    void                      applyActive();
    void                      commit();
    void                      cancel();
    void                      setOpen(bool value);
    void                      updateSaturationValue(Point point);
    void                      updateHue(Point point);
    void                      updateAlpha(Point point);
    void                      setActiveColor(Rgba color);
    [[nodiscard]] int         swatchAt(Point point) const noexcept;
    [[nodiscard]] std::string hexText() const;
    [[nodiscard]] bool        parseEditText();
    [[nodiscard]] Rgba        activeColor() const;

    Rgba                      mValue{};
    Rgba                      mActive{};
    bool                      mEmpty{};
    bool                      mLocalDisabled{};
    Size                      mSize{Size::Medium};
    bool                      mShowAlpha{};
    Format                    mFormat{Format::Hex};
    std::vector<Rgba>         mPredefine{};
    std::function<void(Rgba)> mOnChange{};
    std::function<void(Rgba)> mOnActiveChange{};

    std::string mClearText{std::string{kClearLabel}};
    std::string mConfirmText{std::string{kConfirmLabel}};

    ControlState mState{};
    Rect         mPopup{};
    Panel        mPanel{};
    Point        mPointer{};
    bool         mOpen{};
    bool         mHovered{};
    bool         mFocused{};
    bool         mEditing{};
    bool         mEditFresh{};
    std::string  mEditText{};
    Drag         mDrag{Drag::None};

    float mHue{};
    float mSat{};
    float mVal{};
    float mAlpha{1.f};
};

} // namespace bul
