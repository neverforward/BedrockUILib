#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "bul/widget/Widget.h"

namespace bul {

/// A trail of page names separated by a divider, like `Home / Settings / Audio`.
///
/// The last item is the current page: it is drawn muted and never runs a click
/// handler. An earlier item is a link when it has a handler; it is drawn in the
/// accent colour, highlights on hover and runs the handler when clicked.
class BUL_API Breadcrumb : public Widget {
public:
    struct Item {
        std::string           text{};
        std::function<void()> onClick{};
    };

    Breadcrumb() = default;

    static constexpr std::string_view kTypeName{"Breadcrumb"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    /// Appends an item. It is a link when `onClick` is set, unless it is the
    /// last item (the current page).
    Breadcrumb& item(std::string text, std::function<void()> onClick = {});
    /// The divider drawn between items; "/" by default.
    Breadcrumb& separator(std::string value);
    [[nodiscard]] std::string const& separator() const noexcept { return mSeparator; }
    /// Replaces the handler of the item at `index`; does nothing out of range.
    Breadcrumb& onItemClick(std::size_t index, std::function<void()> callback);
    [[nodiscard]] std::vector<Item> const& items() const noexcept { return mItems; }
    [[nodiscard]] std::size_t             count() const noexcept { return mItems.size(); }
    void                                  clear() noexcept { mItems.clear(); mGeometry = {}; }

    /// Whether the item at `index` is clickable: it has a handler and is not the
    /// current page.
    [[nodiscard]] bool isLink(std::size_t index) const noexcept;

    [[nodiscard]] Size measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void               layout(Rect const& outer, Theme const&, Canvas const&) override;
    void               paintContent(Canvas&, Theme const&) const override;
    [[nodiscard]] Widget* hitTest(Point point) override;
    [[nodiscard]] bool    interactive() const noexcept override;
    void                  activateAt(Point point) override;
    void                  setHovered(bool hovered) override;
    void                  setPointer(Point point) override;

private:
    struct Geometry {
        std::vector<Rect> items{};
        std::vector<Rect> separators{};
    };

    [[nodiscard]] static Geometry buildGeometry(
        std::vector<Item> const& items,
        std::string const&       separator,
        Rect const&              box,
        Theme const&             theme,
        Canvas const&            canvas
    );
    [[nodiscard]] int itemAt(Point point) const noexcept;

    std::vector<Item> mItems{};
    std::string       mSeparator{"/"};
    Geometry          mGeometry{};
    int               mHoveredItem{-1};
    bool              mHovered{};
};

} // namespace bul
