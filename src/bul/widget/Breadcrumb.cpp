#include "bul/widget/Breadcrumb.h"

#include <algorithm>
#include <utility>

#include "bul/Theme.h"

namespace bul {

namespace {

constexpr float kScale  = 0.85f;
constexpr float kPadX   = 4.f;
constexpr float kPadY   = 2.f;
constexpr float kSepGap = 2.f; // on each side of the separator

[[nodiscard]] float textScale(Theme const& theme) noexcept { return theme.fontScale * kScale; }

} // namespace

Breadcrumb& Breadcrumb::item(std::string text, std::function<void()> onClick) {
    mItems.push_back(Item{std::move(text), std::move(onClick)});
    mHoveredItem = -1;
    return *this;
}

Breadcrumb& Breadcrumb::separator(std::string value) {
    mSeparator = std::move(value);
    return *this;
}

Breadcrumb& Breadcrumb::onItemClick(std::size_t index, std::function<void()> callback) {
    if (index < mItems.size()) {
        mItems[index].onClick = std::move(callback);
    }
    return *this;
}

bool Breadcrumb::isLink(std::size_t index) const noexcept {
    return index + 1 < mItems.size() && mItems[index].onClick != nullptr;
}

Breadcrumb::Geometry Breadcrumb::buildGeometry(
    std::vector<Item> const& items,
    std::string const&       separator,
    Rect const&              box,
    Theme const&             theme,
    Canvas const&            canvas
) {
    Geometry       out;
    float const    scale      = textScale(theme);
    float const    lineHeight = canvas.lineHeight(scale);
    float const    itemHeight = lineHeight + 2.f * kPadY;
    float const    sepSlot    = canvas.textWidth(separator, scale) + 2.f * kSepGap;
    float const    y          = box.y + (box.height - itemHeight) * 0.5f;
    float          x          = box.x;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i > 0) {
            out.separators.push_back({x, y, sepSlot, itemHeight});
            x += sepSlot;
        }
        float const width = canvas.textWidth(items[i].text, scale) + 2.f * kPadX;
        out.items.push_back({x, y, width, itemHeight});
        x += width;
    }
    return out;
}

int Breadcrumb::itemAt(Point point) const noexcept {
    for (std::size_t i = 0; i < mGeometry.items.size(); ++i) {
        if (mGeometry.items[i].contains(point)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

Size Breadcrumb::measureContent(float, Theme const& theme, Canvas const& canvas) const {
    if (mItems.empty()) {
        return {mMargin.horizontal(), mMargin.vertical()};
    }
    Geometry const geometry = buildGeometry(mItems, mSeparator, {0.f, 0.f, 0.f, 0.f}, theme, canvas);
    float          width    = 0.f;
    for (auto const& rect : geometry.items) {
        width = std::max(width, rect.right());
    }
    float const height = canvas.lineHeight(textScale(theme)) + 2.f * kPadY;
    return {width + mMargin.horizontal(), height + mMargin.vertical()};
}

void Breadcrumb::layout(Rect const& outer, Theme const& theme, Canvas const& canvas) {
    Widget::layout(outer, theme, canvas);
    mGeometry = buildGeometry(mItems, mSeparator, mBounds, resolvedTheme(theme), canvas);
}

void Breadcrumb::paintContent(Canvas& canvas, Theme const& theme) const {
    if (mItems.empty()) {
        return;
    }
    Geometry const geometry = mGeometry.items.size() == mItems.size()
                                  ? mGeometry
                                  : buildGeometry(mItems, mSeparator, mBounds, theme, canvas);
    float const scale      = textScale(theme);
    float const lineHeight = canvas.lineHeight(scale);
    for (std::size_t i = 0; i < mItems.size() && i < geometry.items.size(); ++i) {
        Rect const& rect = geometry.items[i];
        bool const  link = isLink(i);
        if (link && mHovered && static_cast<int>(i) == mHoveredItem) {
            Widget::paintBox(canvas, rect, theme.borderRadius, theme.accent.withAlpha(0.16f), 1.f, 0.f);
        }
        Rgba color = link ? theme.accent : (i + 1 == mItems.size() ? theme.textMuted : theme.text);
        if (theme.color) {
            color = *theme.color;
        }
        float const textY = rect.y + (rect.height - lineHeight) * 0.5f;
        canvas.text(mItems[i].text, {rect.x, textY}, rect.width, color, scale, Align::Center);

        if (i + 1 < mItems.size() && i < geometry.separators.size()) {
            Rect const& slot = geometry.separators[i];
            canvas.text(mSeparator, {slot.x, textY}, slot.width, theme.textMuted, scale, Align::Center);
        }
    }
}

Widget* Breadcrumb::hitTest(Point point) {
    if (!displayed() || !mBounds.contains(point)) {
        return nullptr;
    }
    return interactive() ? this : nullptr;
}

bool Breadcrumb::interactive() const noexcept {
    if (mOnClick) {
        return true;
    }
    for (std::size_t i = 0; i + 1 < mItems.size(); ++i) {
        if (isLink(i)) {
            return true;
        }
    }
    return false;
}

void Breadcrumb::activateAt(Point point) {
    int const index = itemAt(point);
    if (index >= 0 && isLink(static_cast<std::size_t>(index))) {
        mItems[static_cast<std::size_t>(index)].onClick();
    }
}

void Breadcrumb::setHovered(bool hovered) {
    mHovered = hovered;
    if (!hovered) {
        mHoveredItem = -1;
    }
}

void Breadcrumb::setPointer(Point point) {
    if (!mHovered) {
        return;
    }
    int const index  = itemAt(point);
    mHoveredItem     = index >= 0 && isLink(static_cast<std::size_t>(index)) ? index : -1;
}

} // namespace bul
