#pragma once

#include <functional>
#include <string>
#include <string_view>

#include "bul/widget/Widget.h"

namespace bul::spec {
struct Slider;
}

namespace bul {

/// A horizontal slider for picking a number in a range.
///
/// The look follows the game's own options slider: a raised rounded track with
/// the label centred on it and a narrow light handle whose position is the value.
/// `text` is a plain label, drawn as written; a caller that wants the value in
/// the label updates it from `onValueChange` (with `valueText()` for the
/// formatting).
///
/// Dragging (or clicking anywhere on the track) picks the value under the
/// pointer; the arrow keys move by one step (Shift makes the step ten times
/// larger), Home and End jump to the ends. Setting `value` from code is silent:
/// `onValueChange` only fires for player input.
class BUL_API Slider final : public Widget {
public:
    Slider();

    static constexpr std::string_view kTypeName{"Slider"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    /// The centred label, drawn as written. Update it yourself from
    /// `onValueChange` if the label should show the value.
    Slider&                          text(std::string value);
    [[nodiscard]] std::string const& text() const noexcept { return mText; }

    /// The ends of the range. The defaults are 0 and 100, like the HTML range.
    Slider&             minimum(float value) noexcept;
    Slider&             maximum(float value) noexcept;
    [[nodiscard]] float minimum() const noexcept { return mMinimum; }
    [[nodiscard]] float maximum() const noexcept { return mMaximum; }

    /// The granularity of the value; 0 makes the slider continuous.
    Slider&             step(float value) noexcept;
    [[nodiscard]] float step() const noexcept { return mStep; }

    /// Programmatic value: clamped to the range and snapped to `step`, without
    /// firing `onValueChange`.
    Slider&             value(float value) noexcept;
    [[nodiscard]] float value() const noexcept { return mValue; }
    /// How far along the track the value is, from 0 to 1.
    [[nodiscard]] float fraction() const noexcept;

    /// The value formatted for a label the caller builds: "42", "0.5", at most
    /// three decimals with the trailing zeros trimmed.
    [[nodiscard]] std::string valueText() const;

    /// Fires when a click, drag or key changes the value.
    Slider& onValueChange(std::function<void(float)> callback);

    Slider&            disabled(bool value);
    [[nodiscard]] bool disabled() const noexcept { return mLocalDisabled || mState.disabled; }

    /// Focusable, but the player cannot change the value.
    Slider&            readOnly(bool value);
    [[nodiscard]] bool readOnly() const noexcept { return mLocalReadOnly; }

    Slider&            invalid(bool value);
    Slider&            required(bool value) noexcept;
    [[nodiscard]] bool required() const noexcept { return mLocalRequired || mState.required; }

    [[nodiscard]] bool state(std::string_view name) const override {
        return name == "disabled" ? disabled() : name == "read-only" ? readOnly() : Widget::state(name);
    }

    /// Applies a spec node; the spec layer calls this so the mapping lives here.
    Slider& apply(spec::Slider const& node);

    [[nodiscard]] Size measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void               paintContent(Canvas&, Theme const&) const override;
    void               setHovered(bool hovered) override { mHovered = hovered; }
    void               setFocused(bool focused) override { mFocused = focused; }
    void               activateAt(Point point) override;
    [[nodiscard]] bool interactive() const noexcept override { return !disabled(); }
    [[nodiscard]] bool focusable() const noexcept override { return !disabled(); }
    [[nodiscard]] bool press(Point point) override;
    void               drag(Point point) override;
    void               release() override;
    bool               key(KeyStroke const& stroke) override;
    void               setControlState(ControlState const& state) override { mState = state; }

private:
    [[nodiscard]] float       clampValue(float raw) const noexcept;
    [[nodiscard]] float       valueAt(Point point) const noexcept;
    void                      setFromInput(float raw);
    void                      stepBy(float delta);

    std::string                mText{};
    std::function<void(float)> mOnValueChange{};
    ControlState               mState{};
    float                      mMinimum{};
    float                      mMaximum{100.f};
    float                      mStep{1.f};
    float                      mValue{};
    bool                       mLocalDisabled{};
    bool                       mLocalReadOnly{};
    bool                       mLocalInvalid{};
    bool                       mLocalRequired{};
    bool                       mHovered{};
    bool                       mFocused{};
};

} // namespace bul
