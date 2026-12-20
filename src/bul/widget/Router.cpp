#include "bul/widget/Router.h"

#include <utility>

#include "bul/widget/ScrollView.h"

namespace bul {

namespace {

/// Finds the first widget below `node` (or `node` itself) whose id is `id`.
[[nodiscard]] Widget* findById(Widget& node, std::string_view id) {
    if (node.id() == id) {
        return &node;
    }
    for (Widget* child : node.children()) {
        if (child != nullptr) {
            if (Widget* found = findById(*child, id); found != nullptr) {
                return found;
            }
        }
    }
    return nullptr;
}

} // namespace

Router& Router::page(std::string path, PageFactory factory) {
    for (auto& entry : mPages) {
        if (entry.path == path) {
            entry.factory = std::move(factory);
            return *this;
        }
    }
    mPages.push_back(Entry{std::move(path), std::move(factory)});
    return *this;
}

Router& Router::fallback(PageFactory factory) {
    mFallback = std::move(factory);
    return *this;
}

Router::PageFactory const* Router::findPage(std::string_view path) const {
    for (auto const& entry : mPages) {
        if (entry.path == path) {
            return &entry.factory;
        }
    }
    return nullptr;
}

bool Router::hasPage(std::string_view path) const { return findPage(path) != nullptr; }

std::vector<std::string> Router::paths() const {
    std::vector<std::string> out;
    out.reserve(mPages.size());
    for (auto const& entry : mPages) {
        out.push_back(entry.path);
    }
    return out;
}

Router& Router::onRouteChange(std::function<void(Route const& route)> callback) {
    if (callback) {
        mCallbacks.push_back(std::move(callback));
    }
    return *this;
}

bool Router::navigate(std::string_view path, std::string_view section, Query query) {
    Route route;
    route.path    = std::string{path};
    route.section = std::string{section};
    route.query.reserve(query.size());
    for (auto const& [key, value] : query) {
        route.query.emplace_back(std::string{key}, std::string{value});
    }
    return navigate(route);
}

bool Router::navigate(Route const& route) {
    if (findPage(route.path) == nullptr && !mFallback) {
        return false;
    }
    mPendingRoute = route;
    mPending      = true;
    return true;
}

void Router::applyPending() const {
    if (!mPending && mPage) {
        return;
    }
    Route const&      target     = mPending ? mPendingRoute : mRoute;
    PageFactory const* factory   = findPage(target.path);
    if (factory == nullptr) {
        factory = &mFallback;
    }
    if (factory == nullptr || !*factory) {
        mPending = false;
        return;
    }
    auto page = (*factory)(target);
    if (!page) {
        mPending = false;
        return;
    }
    page->setParent(const_cast<Router*>(this));
    mPage           = std::move(page);
    mRoute          = target;
    mPending        = false;
    mSectionPending = !mRoute.section.empty();
    // Copy the routes so a callback that navigates again does not invalidate
    // the reference passed to the remaining callbacks.
    Route const settled = mRoute;
    for (auto const& callback : mCallbacks) {
        if (callback) {
            callback(settled);
        }
    }
}

void Router::scrollToSection() const {
    if (!mPage || mRoute.section.empty()) {
        return;
    }
    Widget* const target = findById(*mPage, mRoute.section);
    if (target == nullptr) {
        return;
    }
    for (Widget* ancestor = target->parent(); ancestor != nullptr; ancestor = ancestor->parent()) {
        if (auto* view = dynamic_cast<ScrollView*>(ancestor)) {
            view->scrollTo(view->offset() + target->bounds().y - view->bounds().y);
        }
    }
}

std::vector<Widget*> Router::children() const {
    applyPending();
    if (mPage) {
        return {mPage.get()};
    }
    return {};
}

Size Router::measureContent(float availableWidth, Theme const& theme, Canvas const& canvas) const {
    applyPending();
    if (!mPage) {
        return {};
    }
    return mPage->measure(availableWidth, theme, canvas);
}

void Router::layout(Rect const& outer, Theme const& theme, Canvas const& canvas) {
    Widget::layout(outer, theme, canvas);
    applyPending();
    if (!mPage) {
        return;
    }
    mPage->layout(mBounds, theme, canvas);
    if (mSectionPending) {
        mSectionPending = false;
        scrollToSection();
    }
}

void Router::paintContent(Canvas& canvas, Theme const& theme) const {
    if (mPage) {
        mPage->paint(canvas, theme);
    }
}

Widget* Router::hitTest(Point point) {
    if (!displayed()) {
        return nullptr;
    }
    if (mPage) {
        if (Widget* hit = mPage->hitTest(point)) {
            return hit;
        }
    }
    return mBounds.contains(point) ? this : nullptr;
}

void Router::setControlState(ControlState const& state) {
    if (mPage) {
        mPage->setControlState(state);
    }
}

void Router::collectFocusables(std::vector<Widget*>& out) {
    if (!displayed()) {
        return;
    }
    if (mPage) {
        mPage->collectFocusables(out);
    }
}

void Router::collectOverlays(std::vector<Widget*>& out) {
    if (mPage) {
        mPage->collectOverlays(out);
    }
}

bool Router::wheel(Point point, float delta) {
    if (!displayed() || !mBounds.contains(point)) {
        return false;
    }
    return mPage ? mPage->wheel(point, delta) : false;
}

bool Router::wheelX(Point point, float delta) {
    if (!displayed() || !mBounds.contains(point)) {
        return false;
    }
    return mPage ? mPage->wheelX(point, delta) : false;
}

} // namespace bul
