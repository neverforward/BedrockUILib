#pragma once

#include <string>
#include <string_view>
#include <utility>

#include "bul/widget/Widget.h"

namespace bul {

/// A small label that annotates other content, e.g. a "Recommended" marker next
/// to a field label. It is decoration only: not focusable and not interactive.
class BUL_API Badge final : public Widget {
public:
    enum class Variant { Default, Secondary, Outline, Destructive };

    explicit Badge(std::string text, Variant variant = Variant::Default);

    /// The pill's text; a script updates a badge through this.
    Badge& text(std::string value) {
        mText = std::move(value);
        return *this;
    }

    Badge& variant(Variant value) noexcept {
        mVariant = value;
        return *this;
    }

    [[nodiscard]] Variant            variant() const noexcept { return mVariant; }
    [[nodiscard]] std::string const& text() const noexcept { return mText; }

    static constexpr std::string_view kTypeName{"Badge"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    [[nodiscard]] Size measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void               paintContent(Canvas&, Theme const&) const override;

private:
    std::string mText;
    Variant     mVariant{Variant::Default};
};

} // namespace bul
