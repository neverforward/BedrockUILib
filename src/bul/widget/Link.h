#pragma once

#include <functional>
#include <string>
#include <string_view>
#include <utility>

#include "bul/widget/Widget.h"

namespace bul {

/// A text-only link: the label is drawn in the accent colour with an underline
/// that becomes fully opaque while hovered, and the click handler runs when the
/// link is clicked.
class BUL_API Link : public Widget {
public:
    explicit Link(std::string text = {}, std::function<void()> onClick = {});

    static constexpr std::string_view kTypeName{"Link"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    Link& text(std::string value) {
        mText = std::move(value);
        return *this;
    }
    [[nodiscard]] std::string const& text() const noexcept { return mText; }

    /// Replaces the click handler the constructor took.
    Link& onClick(std::function<void()> callback) {
        Widget::onClick(std::move(callback));
        return *this;
    }

    /// Font scale relative to the theme's base text size (1 by default).
    Link&              size(float scale) noexcept {
        mScale = scale;
        return *this;
    }
    [[nodiscard]] float size() const noexcept { return mScale; }

    [[nodiscard]] Size measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void               paintContent(Canvas&, Theme const&) const override;

private:
    std::string mText{};
    float       mScale{1.f};
};

} // namespace bul
