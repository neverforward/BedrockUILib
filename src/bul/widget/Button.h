#pragma once

#include <functional>
#include <string>
#include <utility>

#include "bul/widget/Widget.h"

namespace bul::spec {
struct Button;
}

namespace bul {

/// A push button.
///
/// `Type` follows the usual variant set: a default filled button, a quieter
/// secondary one, a destructive one for actions that delete, an outlined one on
/// a transparent surface, and a link that is text only. `Size` changes the text
/// scale and the padding, not the colour.
class BUL_API Button final : public Widget {
public:
    static constexpr std::string_view kTypeName{"Button"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    [[nodiscard]] bool state(std::string_view name) const override {
        return name == "disabled" ? disabled() : Widget::state(name);
    }

    /// Applies a spec node; the spec layer calls this so the mapping lives here.
    Button& apply(spec::Button const& node);

    enum class Type { Default, Secondary, Destructive, Outline, Link };
    enum class Size { XSmall, Small, Default, Large };

    explicit Button(std::string text, std::function<void()> onClick = {});

    /// The caption. A script updates a button through this; the action stays.
    Button& text(std::string value) {
        mText = std::move(value);
        return *this;
    }
    [[nodiscard]] std::string const& text() const noexcept { return mText; }

    Button& type(Type value) noexcept {
        mType = value;
        return *this;
    }
    Button& size(Size value) noexcept {
        mSize = value;
        return *this;
    }
    Button& disabled(bool value) {
        mLocalDisabled = value;
        return *this;
    }

    [[nodiscard]] Type type() const noexcept { return mType; }
    [[nodiscard]] Size size() const noexcept { return mSize; }
    [[nodiscard]] bool disabled() const noexcept { return mLocalDisabled || mState.disabled; }

    // Qualified: Button::Size (the variant enum) shadows bul::Size inside the class.
    [[nodiscard]] bul::Size measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void                    paintContent(Canvas&, Theme const&) const override;
    void                    setHovered(bool hovered) override { mHovered = hovered; }
    void                    activate() override;
    [[nodiscard]] bool      interactive() const noexcept override { return !disabled(); }
    void                    setControlState(ControlState const& state) override { mState = state; }

private:
    struct Metrics {
        float textScale;
        float padX;
        float padY;
    };

    [[nodiscard]] Metrics metrics(Theme const&) const noexcept;

    std::string           mText;
    std::function<void()> mOnClick;
    Type                  mType{Type::Default};
    Size                  mSize{Size::Default};
    ControlState          mState{};
    bool                  mLocalDisabled{};
    bool                  mHovered{};
};

} // namespace bul
