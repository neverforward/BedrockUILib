#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "bul/widget/Composite.h"

namespace bul {

/// A trail of page names separated by a divider, like `Home / Settings / Audio`.
///
/// It is a composite: a horizontal row of muted `Label` controls (the current
/// page and the separators) and link `Button`s (earlier items with a handler).
/// The last item is the current page and never runs a click handler.
///
/// Changes to the trail are applied on the next measure or layout, so a link's
/// click handler may edit the trail without destroying the link it is running
/// inside.
class BUL_API Breadcrumb : public Composite {
public:
    struct Item {
        std::string           text{};
        std::function<void()> onClick{};
    };

    Breadcrumb();

    static constexpr std::string_view kTypeName{"Breadcrumb"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    /// Appends an item. It is a link when `onClick` is set, unless it is the
    /// last item (the current page).
    Breadcrumb& item(std::string text, std::function<void()> onClick = {});
    /// The divider drawn between items; "/" by default.
    Breadcrumb&                      separator(std::string value);
    [[nodiscard]] std::string const& separator() const noexcept { return mSeparator; }
    /// Replaces the handler of the item at `index`; does nothing out of range.
    Breadcrumb&                            onItemClick(std::size_t index, std::function<void()> callback);
    [[nodiscard]] std::vector<Item> const& items() const noexcept { return mItems; }
    [[nodiscard]] std::size_t              count() const noexcept { return mItems.size(); }
    void                                   clear() noexcept;

    /// Whether the item at `index` is clickable: it has a handler and is not the
    /// current page.
    [[nodiscard]] bool isLink(std::size_t index) const noexcept;
    [[nodiscard]] bool interactive() const noexcept override;

    [[nodiscard]] std::vector<Widget*> children() const override;
    [[nodiscard]] Size                 measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void                               layout(Rect const& outer, Theme const&, Canvas const&) override;
    void                               paintContent(Canvas&, Theme const&) const override;
    [[nodiscard]] Widget*              hitTest(Point point) override;

private:
    /// Rebuilds the row of `Link` and `Label` children when the trail changed.
    void applyPending() const;
    void rebuild();

    std::vector<Item> mItems{};
    std::string       mSeparator{"/"};
    mutable bool      mPending{true};
};

} // namespace bul
