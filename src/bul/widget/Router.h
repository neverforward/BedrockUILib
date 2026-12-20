#pragma once

#include <functional>
#include <initializer_list>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "bul/Route.h"
#include "bul/widget/Widget.h"

namespace bul {

/// A container that shows one page at a time, selected by a Route (the page
/// path, a section and query parameters).
///
/// Pages are registered under a path and built on demand by a factory that
/// receives the whole route, so it can read the query (`route.queryValue(...)`)
/// and the section. `navigate` records the desired route; the page is built and
/// swapped on the next measure or layout, which makes navigating from an event
/// handler (a button's `onClick`, say) safe. A non-empty section scrolls the
/// nearest `ScrollView` ancestors so the descendant with that `id` is brought to
/// the top of the viewport.
class BUL_API Router : public Widget {
public:
    static constexpr std::string_view kTypeName{"Router"};

    /// Builds the page for a route.
    using PageFactory = std::function<std::unique_ptr<Widget>(Route const& route)>;

    /// One query entry for the `navigate` overload.
    using QueryEntry = std::pair<std::string_view, std::string_view>;
    using Query      = std::initializer_list<QueryEntry>;

    Router() = default;

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    /// Registers the page for `path` (compared exactly). A later registration of
    /// the same path replaces the factory.
    Router& page(std::string path, PageFactory factory);
    /// The page shown when the route's path is not registered.
    Router& fallback(PageFactory factory);

    /// Switches pages, e.g.
    /// `navigate("path/to/page", "volume", {{"a", "b"}, {"c", "d"}})`.
    /// The section may be empty and the query is optional. Nothing is parsed:
    /// the path is compared exactly with the registered pages. Returns false
    /// when the path has no page and there is no fallback; the route and page
    /// then stay as they were.
    [[nodiscard]] bool navigate(std::string_view path, std::string_view section = {}, Query query = {});
    /// Switches to an already built route.
    [[nodiscard]] bool navigate(Route const& route);

    /// The route asked for last (the pending one when a navigation is waiting
    /// for the next measure or layout).
    [[nodiscard]] Route const& route() const noexcept { return mPending ? mPendingRoute : mRoute; }
    [[nodiscard]] std::string const& currentPath() const noexcept { return route().path; }
    [[nodiscard]] Widget*           currentPage() const noexcept { return mPage.get(); }

    [[nodiscard]] bool                       hasPage(std::string_view path) const;
    [[nodiscard]] std::vector<std::string>   paths() const;
    [[nodiscard]] bool                       hasFallback() const noexcept { return mFallback != nullptr; }

    /// Runs after a page is built and swapped to; the new route is passed in.
    Router& onRouteChange(std::function<void(Route const& route)> callback);

    [[nodiscard]] std::vector<Widget*> children() const override;

    [[nodiscard]] Size measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void               layout(Rect const& outer, Theme const&, Canvas const&) override;
    void               paintContent(Canvas&, Theme const&) const override;
    [[nodiscard]] Widget* hitTest(Point point) override;
    void               setControlState(ControlState const& state) override;
    void               collectFocusables(std::vector<Widget*>& out) override;
    void               collectOverlays(std::vector<Widget*>& out) override;
    [[nodiscard]] bool     wheel(Point point, float delta) override;
    [[nodiscard]] bool     wheelX(Point point, float delta) override;

private:
    struct Entry {
        std::string path;
        PageFactory factory;
    };

    [[nodiscard]] PageFactory const* findPage(std::string_view path) const;
    /// Builds and swaps the page for the pending route, or the initial page.
    void applyPending() const;
    /// Scrolls the scroll views above the widget named by the section.
    void scrollToSection() const;

    std::vector<Entry>                                 mPages{};
    PageFactory                                        mFallback{};
    std::vector<std::function<void(Route const&)>>     mCallbacks{};
    mutable std::unique_ptr<Widget>                    mPage{};
    mutable Route                                      mRoute{};
    mutable Route                                      mPendingRoute{};
    mutable bool                                       mPending{};
    mutable bool                                       mSectionPending{};
};

} // namespace bul
