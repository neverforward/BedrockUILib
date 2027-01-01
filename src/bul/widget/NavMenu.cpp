#include "bul/Spec.h"

#include "bul/widget/NavMenu.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>

#include "bul/Theme.h"
#include "bul/widget/Router.h"

namespace bul {

namespace {

constexpr float kPadX         = 12.f;
constexpr float kHPadX        = 14.f;
constexpr float kRowHeight    = 24.f;
constexpr float kGroupHeight  = 20.f;
constexpr float kCollapsedW   = 36.f;
constexpr float kCollapsedRow = 28.f;
constexpr float kIndent       = 16.f;
constexpr float kIconGap      = 6.f;
constexpr float kArrowW       = 7.f;
constexpr float kArrowGap     = 6.f;
constexpr float kPopupPadX    = 12.f;
constexpr float kPopupPadY    = 4.f;
constexpr float kPopupGap     = 2.f;

[[nodiscard]] bool contains(std::vector<std::string> const& list, std::string const& value) {
    return std::find(list.begin(), list.end(), value) != list.end();
}

[[nodiscard]] std::size_t firstCodePointSize(std::string const& text) noexcept {
    if (text.empty()) {
        return 0;
    }
    std::size_t size = 1;
    while (size < text.size() && (static_cast<unsigned char>(text[size]) & 0xC0u) == 0x80u) {
        ++size;
    }
    return size;
}

void drawArrow(Canvas& canvas, Rgba color, Point center, bool down) {
    if (down) {
        for (int i = 0; i < 3; ++i) {
            float const w = 7.f - 2.f * static_cast<float>(i);
            canvas.fill({center.x - w / 2.f, center.y - 3.f + static_cast<float>(i), w, 1.f}, color, 1.f);
        }
        return;
    }
    constexpr int kWidths[5] = {1, 2, 3, 2, 1};
    for (int i = 0; i < 5; ++i) {
        canvas.fill(
            {center.x - 2.f, center.y - 3.f + static_cast<float>(i), static_cast<float>(kWidths[i]), 1.f},
            color,
            1.f
        );
    }
}

[[nodiscard]] NavMenuItem const* findInList(std::vector<NavMenuItem> const& items, std::string const& index) {
    for (auto const& item : items) {
        if (!item.index.empty() && item.index == index) {
            return &item;
        }
        if (auto const* nested = findInList(item.children, index)) {
            return nested;
        }
    }
    return nullptr;
}

} // namespace

NavMenu::NavMenu() = default;

NavMenu& NavMenu::mode(Mode value) noexcept {
    mMode = value;
    if (mMode == Mode::Horizontal) {
        mCollapse = false;
    }
    return *this;
}

NavMenu& NavMenu::collapse(bool value) noexcept {
    mCollapse = value && mMode == Mode::Vertical;
    return *this;
}

NavMenu& NavMenu::background(Rgba color) noexcept {
    mBackground = color;
    return *this;
}

NavMenu& NavMenu::textColor(Rgba color) noexcept {
    mTextColor = color;
    return *this;
}

NavMenu& NavMenu::activeTextColor(Rgba color) noexcept {
    mActiveTextColor = color;
    return *this;
}

NavMenu& NavMenu::active(std::string index) {
    mActive = std::move(index);
    return *this;
}

NavMenu& NavMenu::opened(std::vector<std::string> indices) {
    mOpened = std::move(indices);
    mPopupPath.clear();
    if (mMode != Mode::Vertical || mCollapse) {
        for (auto const& index : mOpened) {
            bool       found = false;
            auto const path  = findPathOf(index, found);
            if (found && !path.empty()) {
                mPopupPath = path;
                break;
            }
        }
    }
    return *this;
}

NavMenu& NavMenu::uniqueOpened(bool value) noexcept {
    mUniqueOpened = value;
    return *this;
}

NavMenu& NavMenu::trigger(Trigger value) noexcept {
    mTrigger = value;
    return *this;
}

NavMenu& NavMenu::hideDelay(float seconds) noexcept {
    mHideDelay = seconds > 0.f ? seconds : 0.f;
    if (mHideDelay <= 0.f) {
        clearPendingClose();
    }
    return *this;
}

NavMenu& NavMenu::router(bool value) noexcept {
    mRouter = value;
    return *this;
}

NavMenu& NavMenu::attachRouter(Router& router) noexcept {
    mRouterPtr = &router;
    return *this;
}

NavMenu& NavMenu::collapseTransition(bool value) noexcept {
    mCollapseTransition = value;
    return *this;
}

NavMenu& NavMenu::onSelect(Event callback) {
    mOnSelect = std::move(callback);
    return *this;
}

NavMenu& NavMenu::onOpen(Event callback) {
    mOnOpen = std::move(callback);
    return *this;
}

NavMenu& NavMenu::onClose(Event callback) {
    mOnClose = std::move(callback);
    return *this;
}

NavMenu& NavMenu::item(NavMenuItem entry) {
    mItems.push_back(std::move(entry));
    return *this;
}

NavMenu& NavMenu::item(std::string index, std::string title, std::string icon, bool disabled, std::string route) {
    NavMenuItem entry;
    entry.index    = std::move(index);
    entry.title    = std::move(title);
    entry.icon     = std::move(icon);
    entry.disabled = disabled;
    entry.route    = std::move(route);
    mItems.push_back(std::move(entry));
    return *this;
}

NavMenu& NavMenu::subMenu(NavMenuItem submenu) {
    mItems.push_back(std::move(submenu));
    return *this;
}

NavMenu& NavMenu::group(std::string title, std::vector<NavMenuItem> items) {
    NavMenuItem entry;
    entry.title    = std::move(title);
    entry.children = std::move(items);
    mItems.push_back(std::move(entry));
    return *this;
}

bool NavMenu::state(std::string_view name) const {
    if (name == "collapsed") {
        return mCollapse;
    }
    if (name == "horizontal") {
        return mMode == Mode::Horizontal;
    }
    return Widget::state(name);
}

NavMenuItem const* NavMenu::findItemByIndex(std::string const& index) const {
    if (index.empty()) {
        return nullptr;
    }
    return findInList(mItems, index);
}

NavMenuItem const* NavMenu::findItemByPath(std::vector<std::string> const& path) const {
    NavMenuItem const* current = nullptr;
    auto const*        list    = &mItems;
    for (auto const& index : path) {
        current = findInList(*list, index);
        if (current == nullptr) {
            return nullptr;
        }
        list = &current->children;
    }
    return current;
}

std::vector<std::string> NavMenu::findPathOf(std::string const& index, bool& found) const {
    std::vector<std::string> path;
    found                                                     = false;
    std::function<bool(std::vector<NavMenuItem> const&)> walk = [&](std::vector<NavMenuItem> const& items) -> bool {
        for (auto const& item : items) {
            bool const pushed = !item.index.empty();
            if (pushed) {
                path.push_back(item.index);
            }
            if (pushed && item.index == index) {
                found = true;
                return true;
            }
            if (walk(item.children)) {
                return true;
            }
            if (pushed) {
                path.pop_back();
            }
        }
        return false;
    };
    walk(mItems);
    if (!found) {
        path.clear();
    }
    return path;
}

float NavMenu::itemContentWidth(NavMenuItem const& item, Theme const& theme, Canvas const& canvas) const {
    float w = canvas.textWidth(item.title, theme.fontScale);
    if (!item.icon.empty()) {
        w += canvas.textWidth(item.icon, theme.fontScale) + kIconGap;
    }
    if (item.isSubMenu()) {
        w += kArrowGap + kArrowW;
    }
    return w;
}

float NavMenu::verticalWidth(Theme const& theme, Canvas const& canvas) const {
    if (mCollapse) {
        return kCollapsedW;
    }
    float                                                     widest = 0.f;
    std::function<void(std::vector<NavMenuItem> const&, int)> walk   = [&](std::vector<NavMenuItem> const& items,
                                                                           int                             depth) {
        for (auto const& item : items) {
            if (item.isGroup()) {
                float const w = kPadX * 2.f + static_cast<float>(depth) * kIndent
                              + canvas.textWidth(item.title, theme.fontScale * 0.85f);
                widest        = std::max(widest, w);
                walk(item.children, depth + 1);
                continue;
            }
            float const w = kPadX * 2.f + static_cast<float>(depth) * kIndent + itemContentWidth(item, theme, canvas);
            widest        = std::max(widest, w);
            if (item.isSubMenu()) {
                walk(item.children, depth + 1);
            }
        }
    };
    walk(mItems, 0);
    return widest;
}

float NavMenu::verticalHeight(Theme const& theme, Canvas const& canvas) const {
    (void)theme;
    (void)canvas;
    if (mCollapse) {
        float height = 0.f;
        for (auto const& item : mItems) {
            if (!item.isGroup()) {
                height += kCollapsedRow;
            }
        }
        return height;
    }
    float                                                height = 0.f;
    std::function<void(std::vector<NavMenuItem> const&)> walk   = [&](std::vector<NavMenuItem> const& items) {
        for (auto const& item : items) {
            if (item.isGroup()) {
                height += kGroupHeight;
                walk(item.children);
                continue;
            }
            height += kRowHeight;
            if (item.isSubMenu() && contains(mOpened, item.index)) {
                walk(item.children);
            }
        }
    };
    walk(mItems);
    return height;
}

float NavMenu::horizontalWidth(Theme const& theme, Canvas const& canvas) const {
    float                                                width = 0.f;
    std::function<void(std::vector<NavMenuItem> const&)> walk  = [&](std::vector<NavMenuItem> const& items) {
        for (auto const& item : items) {
            if (item.isGroup()) {
                walk(item.children);
                continue;
            }
            width += kHPadX * 2.f + itemContentWidth(item, theme, canvas);
        }
    };
    walk(mItems);
    return width;
}

Size NavMenu::measureContent(float availableWidth, Theme const& theme, Canvas const& canvas) const {
    Size size{};
    if (mMode == Mode::Horizontal) {
        size = {horizontalWidth(theme, canvas), kRowHeight};
    } else {
        size = {verticalWidth(theme, canvas), verticalHeight(theme, canvas)};
        if (availableWidth > 0.f && size.width > availableWidth) {
            size.width = availableWidth;
        }
    }
    return {size.width + mMargin.horizontal(), size.height + mMargin.vertical()};
}

void NavMenu::layout(Rect const& outer, Theme const& theme, Canvas const& canvas) {
    Widget::layout(outer, theme, canvas);
    buildRows(theme, canvas);
    buildPopups(theme, canvas);
}

void NavMenu::buildRows(Theme const& theme, Canvas const& canvas) {
    mRows.clear();
    if (mMode == Mode::Horizontal) {
        float const                    rowHeight = mBounds.height > 0.f ? mBounds.height : kRowHeight;
        float                          x         = mBounds.x;
        std::vector<std::string> const emptyPrefix{};
        std::function<void(NavMenuItem const&, std::vector<std::string> const&)> const addItem =
            [&](NavMenuItem const& item, std::vector<std::string> const& prefix) {
                if (item.isGroup()) {
                    for (auto const& child : item.children) {
                        addItem(child, prefix);
                    }
                    return;
                }
                Row row;
                row.index = item.index;
                row.title = item.title;
                row.icon  = item.icon;
                row.path  = prefix;
                row.path.push_back(item.index);
                row.submenu   = item.isSubMenu();
                row.disabled  = item.disabled;
                row.active    = item.index == mActive && !item.isSubMenu();
                row.expanded  = row.submenu && contains(mPopupPath, item.index);
                row.rect      = {x, mBounds.y, kHPadX * 2.f + itemContentWidth(item, theme, canvas), rowHeight};
                x            += row.rect.width;
                mRows.push_back(std::move(row));
            };
        for (auto const& item : mItems) {
            addItem(item, emptyPrefix);
        }
        return;
    }

    float y = mBounds.y;
    if (mCollapse) {
        for (auto const& item : mItems) {
            if (item.isGroup()) {
                continue;
            }
            Row row;
            row.index     = item.index;
            row.title     = item.title;
            row.icon      = item.icon;
            row.path      = {item.index};
            row.submenu   = item.isSubMenu();
            row.disabled  = item.disabled;
            row.active    = item.index == mActive;
            row.expanded  = row.submenu && contains(mPopupPath, item.index);
            row.rect      = {mBounds.x, y, mBounds.width, kCollapsedRow};
            y            += kCollapsedRow;
            mRows.push_back(std::move(row));
        }
        return;
    }

    std::function<void(std::vector<NavMenuItem> const&, int, std::vector<std::string> const&)> walk =
        [&](std::vector<NavMenuItem> const& items, int depth, std::vector<std::string> const& prefix) {
            for (auto const& item : items) {
                if (item.isGroup()) {
                    Row row;
                    row.group  = true;
                    row.title  = item.title;
                    row.depth  = depth;
                    row.rect   = {mBounds.x, y, mBounds.width, kGroupHeight};
                    y         += kGroupHeight;
                    mRows.push_back(std::move(row));
                    walk(item.children, depth + 1, prefix);
                    continue;
                }
                Row row;
                row.index = item.index;
                row.title = item.title;
                row.icon  = item.icon;
                row.path  = prefix;
                row.path.push_back(item.index);
                row.submenu   = item.isSubMenu();
                row.disabled  = item.disabled;
                row.active    = item.index == mActive && !item.isSubMenu();
                row.expanded  = row.submenu && contains(mOpened, item.index);
                row.depth     = depth;
                row.rect      = {mBounds.x, y, mBounds.width, kRowHeight};
                y            += kRowHeight;
                mRows.push_back(std::move(row));
                if (item.isSubMenu() && row.expanded) {
                    walk(item.children, depth + 1, row.path);
                }
            }
        };
    walk(mItems, 0, {});
}

void NavMenu::buildPopups(Theme const& theme, Canvas const& canvas) {
    mPopups.clear();
    if (mPopupPath.empty()) {
        return;
    }
    std::vector<std::string> prefix;
    for (std::size_t depth = 0; depth < mPopupPath.size(); ++depth) {
        prefix.push_back(mPopupPath[depth]);
        NavMenuItem const* submenu = findItemByPath(prefix);
        if (submenu == nullptr || !submenu->isSubMenu()) {
            break;
        }
        std::vector<Row>                                                                      rows;
        float                                                                                 contentWidth = 0.f;
        float                                                                                 height = kPopupPadY * 2.f;
        std::function<void(std::vector<NavMenuItem> const&, std::vector<std::string> const&)> walk =
            [&](std::vector<NavMenuItem> const& items, std::vector<std::string> const& parentPath) {
                for (auto const& item : items) {
                    if (item.isGroup()) {
                        Row row;
                        row.group     = true;
                        row.title     = item.title;
                        row.rect      = {0.f, 0.f, 0.f, kGroupHeight};
                        contentWidth  = std::max(contentWidth, canvas.textWidth(item.title, theme.fontScale * 0.85f));
                        height       += kGroupHeight;
                        rows.push_back(std::move(row));
                        walk(item.children, parentPath);
                        continue;
                    }
                    Row row;
                    row.index = item.index;
                    row.title = item.title;
                    row.icon  = item.icon;
                    row.path  = parentPath;
                    row.path.push_back(item.index);
                    row.submenu   = item.isSubMenu();
                    row.disabled  = item.disabled;
                    row.active    = item.index == mActive && !item.isSubMenu();
                    row.expanded  = false;
                    row.rect      = {0.f, 0.f, 0.f, kRowHeight};
                    contentWidth  = std::max(contentWidth, itemContentWidth(item, theme, canvas));
                    height       += kRowHeight;
                    rows.push_back(std::move(row));
                }
            };
        walk(submenu->children, prefix);

        float const width = kPopupPadX * 2.f + contentWidth;
        Rect        rect{};
        if (depth == 0) {
            Row const* anchor = nullptr;
            for (auto const& row : mRows) {
                if (row.index == mPopupPath[0]) {
                    anchor = &row;
                    break;
                }
            }
            if (mMode == Mode::Horizontal) {
                rect = {
                    anchor != nullptr ? anchor->rect.x : mBounds.x,
                    anchor != nullptr ? anchor->rect.bottom() + kPopupGap : mBounds.bottom() + kPopupGap,
                    width,
                    height,
                };
            } else {
                rect = {
                    mBounds.right() + kPopupGap,
                    anchor != nullptr ? anchor->rect.y : mBounds.y,
                    width,
                    height,
                };
            }
        } else {
            Popup const& parent    = mPopups.back();
            Row const*   parentRow = nullptr;
            for (auto const& row : parent.rows) {
                if (row.index == mPopupPath[depth]) {
                    parentRow = &row;
                    break;
                }
            }
            rect = {
                parent.rect.right() + kPopupGap,
                parentRow != nullptr ? parentRow->rect.y : parent.rect.y + kPopupPadY,
                width,
                height,
            };
        }
        float y = rect.y + kPopupPadY;
        for (auto& row : rows) {
            row.rect  = {rect.x, y, rect.width, row.group ? kGroupHeight : kRowHeight};
            y        += row.rect.height;
        }
        mPopups.push_back(Popup{rect, std::move(rows), prefix});
    }
}

NavMenu::Row const* NavMenu::rowAt(Point point) const {
    for (auto it = mPopups.rbegin(); it != mPopups.rend(); ++it) {
        for (auto const& row : it->rows) {
            if (!row.group && row.rect.contains(point)) {
                return &row;
            }
        }
    }
    for (auto const& row : mRows) {
        if (!row.group && row.rect.contains(point)) {
            return &row;
        }
    }
    return nullptr;
}

void NavMenu::updateHoverPath() {
    mHoverPath.clear();
    if (Row const* const row = rowAt(mPointer); row != nullptr && !row->path.empty()) {
        mHoverPath = row->path;
    }
}

void NavMenu::setHovered(bool hovered) {
    mHovered = hovered;
    if (!hovered) {
        mHoverPath.clear();
        clearPendingClose();
    }
}

void NavMenu::clearPendingClose() noexcept {
    mPendingClose = false;
    mPendingPath.clear();
}

void NavMenu::setPointer(Point point) {
    mPointer = point;
    updateHoverPath();
    if (mTrigger != Trigger::Hover) {
        return;
    }
    if (mMode == Mode::Vertical && !mCollapse) {
        return; // inline submenus open on click
    }
    std::vector<std::string> desired;
    bool                     found     = false;
    bool                     onMenuRow = false;
    for (auto it = mPopups.rbegin(); it != mPopups.rend() && !found; ++it) {
        for (auto const& row : it->rows) {
            if (row.group || !row.rect.contains(point)) {
                continue;
            }
            desired = it->path;
            if (row.submenu && !row.disabled) {
                desired.push_back(row.index);
            }
            found = true;
            break;
        }
    }
    if (!found) {
        for (auto const& row : mRows) {
            if (row.group || !row.rect.contains(point)) {
                continue;
            }
            if (row.submenu && !row.disabled) {
                desired = {row.index};
            }
            found     = true;
            onMenuRow = true;
            break;
        }
    }

    if (desired == mPopupPath) {
        clearPendingClose();
        return;
    }
    bool const extends =
        desired.size() > mPopupPath.size() && std::equal(mPopupPath.begin(), mPopupPath.end(), desired.begin());
    if (onMenuRow || extends) {
        // Pointing at a menu item (switching submenus) or opening a deeper level
        // applies at once.
        clearPendingClose();
        setPopupPath(desired);
        return;
    }
    if (mHideDelay <= 0.f) {
        clearPendingClose();
        setPopupPath(desired);
        return;
    }
    // Leaving a popup (or crossing the gap between an item and its popup): wait
    // hideDelay before the popup closes, so the pointer has time to get there.
    auto const now = std::chrono::steady_clock::now();
    if (!mPendingClose || mPendingPath != desired) {
        mPendingClose = true;
        mPendingPath  = desired;
        mPendingDeadline =
            now
            + std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<float>(mHideDelay));
    }
    if (now >= mPendingDeadline) {
        clearPendingClose();
        setPopupPath(desired);
    }
}

void NavMenu::setPopupPath(std::vector<std::string> const& next) {
    if (next == mPopupPath) {
        return;
    }
    clearPendingClose();
    std::size_t common = 0;
    while (common < mPopupPath.size() && common < next.size() && mPopupPath[common] == next[common]) {
        ++common;
    }
    for (std::size_t i = mPopupPath.size(); i > common; --i) {
        std::vector<std::string> path(mPopupPath.begin(), mPopupPath.begin() + static_cast<std::ptrdiff_t>(i));
        std::string const        index = path.back();
        if (mOnClose) {
            mOnClose(index, path);
        }
    }
    for (std::size_t i = common; i < next.size(); ++i) {
        std::vector<std::string> path(next.begin(), next.begin() + static_cast<std::ptrdiff_t>(i + 1));
        std::string const        index = path.back();
        if (mOnOpen) {
            mOnOpen(index, path);
        }
    }
    mPopupPath = next;
    mPopups.clear();
}

void NavMenu::toggleInline(std::string const& index, std::vector<std::string> const& path) {
    auto const it = std::find(mOpened.begin(), mOpened.end(), index);
    if (it != mOpened.end()) {
        mOpened.erase(it);
        if (mOnClose) {
            mOnClose(index, path);
        }
        return;
    }
    if (mUniqueOpened) {
        std::vector<std::string> const others = mOpened;
        mOpened.clear();
        for (auto const& other : others) {
            bool       found     = false;
            auto const otherPath = findPathOf(other, found);
            if (found && mOnClose) {
                mOnClose(other, otherPath);
            }
        }
    }
    mOpened.push_back(index);
    if (mOnOpen) {
        mOnOpen(index, path);
    }
}

void NavMenu::select(std::string const& index, std::vector<std::string> const& path) {
    // Copy the arguments first: `index` and `path` may point into a popup row,
    // and closing the popup below destroys it.
    std::string const              selectedIndex = index;
    std::vector<std::string> const selectedPath  = path;

    NavMenuItem const* item = findItemByIndex(selectedIndex);
    if (item == nullptr || item->disabled || item->isSubMenu() || item->isGroup()) {
        return;
    }
    std::string const route = item->route.empty() ? selectedIndex : item->route;
    mActive                 = selectedIndex;
    if (!mPopupPath.empty()) {
        setPopupPath({});
    }
    if (mOnSelect) {
        mOnSelect(selectedIndex, selectedPath);
    }
    if (mRouter && mRouterPtr != nullptr) {
        (void)mRouterPtr->navigate(route);
    }
}

void NavMenu::activateAt(Point point) {
    for (auto it = mPopups.rbegin(); it != mPopups.rend(); ++it) {
        for (auto const& row : it->rows) {
            if (row.group || !row.rect.contains(point)) {
                continue;
            }
            if (row.disabled) {
                return;
            }
            if (row.submenu) {
                std::vector<std::string> target = it->path;
                target.push_back(row.index);
                if (mTrigger == Trigger::Hover) {
                    setPopupPath(target);
                } else if (mPopupPath == target) {
                    setPopupPath(it->path); // clicking the open submenu closes its popup
                } else {
                    setPopupPath(target);
                }
                return;
            }
            select(row.index, row.path);
            return;
        }
    }
    for (auto const& row : mRows) {
        if (!row.rect.contains(point)) {
            continue;
        }
        if (row.group || row.disabled) {
            return;
        }
        if (row.submenu) {
            if (mMode == Mode::Vertical && !mCollapse) {
                toggleInline(row.index, row.path);
            } else {
                std::vector<std::string> const target{row.index};
                if (mPopupPath == target) {
                    setPopupPath({});
                } else {
                    setPopupPath(target);
                }
            }
            return;
        }
        select(row.index, row.path);
        return;
    }
    if (!mPopupPath.empty()) {
        setPopupPath({});
    }
}

void NavMenu::collectOverlays(std::vector<Widget*>& out) {
    if (!mPopups.empty()) {
        out.push_back(this);
    }
}

Widget* NavMenu::overlayHitTest(Point) { return mPopups.empty() ? nullptr : this; }

void NavMenu::dismissOverlay() {
    clearPendingClose();
    if (!mPopupPath.empty()) {
        setPopupPath({});
    }
}

NavMenu& NavMenu::open(std::string const& index) {
    NavMenuItem const* item = findItemByIndex(index);
    if (item == nullptr || !item->isSubMenu() || item->disabled) {
        return *this;
    }
    bool                           found = false;
    std::vector<std::string> const path  = findPathOf(index, found);
    if (!found) {
        return *this;
    }
    if (mMode == Mode::Vertical && !mCollapse) {
        if (std::find(mOpened.begin(), mOpened.end(), index) == mOpened.end()) {
            if (mUniqueOpened) {
                std::vector<std::string> const others = mOpened;
                mOpened.clear();
                for (auto const& other : others) {
                    bool       otherFound = false;
                    auto const otherPath  = findPathOf(other, otherFound);
                    if (otherFound && mOnClose) {
                        mOnClose(other, otherPath);
                    }
                }
            }
            mOpened.push_back(index);
            if (mOnOpen) {
                mOnOpen(index, path);
            }
        }
    } else {
        setPopupPath(path);
    }
    return *this;
}

NavMenu& NavMenu::close(std::string const& index) {
    bool       found = false;
    auto const path  = findPathOf(index, found);
    if (!found) {
        return *this;
    }
    if (mMode == Mode::Vertical && !mCollapse) {
        auto const it = std::find(mOpened.begin(), mOpened.end(), index);
        if (it != mOpened.end()) {
            mOpened.erase(it);
            if (mOnClose) {
                mOnClose(index, path);
            }
        }
    } else {
        auto const it = std::find(mPopupPath.begin(), mPopupPath.end(), index);
        if (it != mPopupPath.end()) {
            std::vector<std::string> next(mPopupPath.begin(), it);
            setPopupPath(next);
        }
    }
    return *this;
}

void NavMenu::paintRow(Canvas& canvas, Theme const& theme, NavMenu::Row const& row, bool popupRow) const {
    Rgba const  textBase  = mTextColor.value_or(theme.text);
    Rgba const  activeCol = mActiveTextColor.value_or(theme.accent);
    float const scale     = theme.fontScale;
    float const lineH     = canvas.lineHeight(scale);
    bool const  hovered   = !row.group && !row.path.empty() && mHoverPath == row.path;

    if (hovered && !row.disabled && !row.active) {
        Rect const highlight =
            popupRow ? Rect{row.rect.x + 1.f, row.rect.y, row.rect.width - 2.f, row.rect.height} : row.rect;
        canvas.fill(highlight, Rgba{1.f, 1.f, 1.f, 1.f}, 0.06f);
    }
    if (row.group) {
        float const x = row.rect.x + kPadX + static_cast<float>(row.depth) * kIndent;
        canvas.text(
            row.title,
            {x, row.rect.y + (row.rect.height - canvas.lineHeight(scale * 0.85f)) / 2.f},
            0.f,
            textBase.withAlpha(0.55f),
            scale * 0.85f,
            Align::Left
        );
        return;
    }

    Rgba const ink = row.disabled ? textBase.withAlpha(0.40f) : (row.active ? activeCol : textBase);
    if (row.active && !row.disabled) {
        if (mMode == Mode::Horizontal && !popupRow) {
            canvas.fill({row.rect.x, row.rect.bottom() - 2.f, row.rect.width, 2.f}, activeCol, 1.f);
        } else {
            Rect const highlight =
                popupRow ? Rect{row.rect.x + 1.f, row.rect.y, row.rect.width - 2.f, row.rect.height} : row.rect;
            canvas.fill(highlight, activeCol, 0.10f);
        }
    }

    if (mMode == Mode::Vertical && mCollapse && !popupRow) {
        std::string glyph = row.icon;
        if (glyph.empty()) {
            glyph = row.title.substr(0, firstCodePointSize(row.title));
        }
        float const w = canvas.textWidth(glyph, scale);
        canvas.text(
            glyph,
            {row.rect.x + (row.rect.width - w) / 2.f, row.rect.y + (row.rect.height - lineH) / 2.f},
            0.f,
            ink,
            scale,
            Align::Left
        );
        return;
    }

    float x = row.rect.x;
    if (popupRow) {
        x += kPopupPadX;
    } else {
        x += (mMode == Mode::Horizontal ? kHPadX : kPadX) + static_cast<float>(row.depth) * kIndent;
    }
    float const textY = row.rect.y + (row.rect.height - lineH) / 2.f;
    if (!row.icon.empty()) {
        canvas.text(row.icon, {x, textY}, 0.f, ink, scale, Align::Left);
        x += canvas.textWidth(row.icon, scale) + kIconGap;
    }
    canvas.text(row.title, {x, textY}, 0.f, ink, scale, Align::Left);
    if (row.submenu) {
        if (mMode == Mode::Horizontal && !popupRow) {
            float const ax = x + canvas.textWidth(row.title, scale) + kArrowGap;
            drawArrow(canvas, ink, {ax + kArrowW / 2.f, row.rect.y + row.rect.height / 2.f}, row.expanded);
        } else {
            float const ax   = row.rect.right() - kPadX - kArrowW;
            bool const  down = row.expanded && !popupRow;
            drawArrow(canvas, ink, {ax + kArrowW / 2.f, row.rect.y + row.rect.height / 2.f}, down);
        }
    }
}

void NavMenu::paintContent(Canvas& canvas, Theme const& theme) const {
    Rgba const background = mBackground.value_or(theme.button);
    Widget::paintBox(canvas, mBounds, theme.borderRadius, background, 1.f, 0.f);
    for (auto const& row : mRows) {
        paintRow(canvas, theme, row, false);
    }
}

void NavMenu::paintOverlayContent(Canvas& canvas, Theme const& theme) const {
    Rgba const background = mBackground.value_or(theme.panel);
    for (auto const& popup : mPopups) {
        Widget::paintBox(canvas, popup.rect, theme.borderRadius, background, 1.f, 1.f);
        Widget::paintBorder(canvas, popup.rect, theme.borderRadius, theme.panelBorder, 1.f, 1.f);
        for (auto const& row : popup.rows) {
            paintRow(canvas, theme, row, true);
        }
    }
}

NavMenu& NavMenu::apply(spec::NavMenu const& node) {
    mode(node.mode);
    collapse(node.collapse);
    if (node.background) {
        background(*node.background);
    }
    if (node.textColor) {
        textColor(*node.textColor);
    }
    if (node.activeTextColor) {
        activeTextColor(*node.activeTextColor);
    }
    if (!node.active.empty()) {
        active(node.active);
    }
    opened(node.opened);
    uniqueOpened(node.uniqueOpened);
    trigger(node.trigger);
    hideDelay(node.hideDelay);
    router(node.router);
    collapseTransition(node.collapseTransition);
    for (auto const& entry : node.items) {
        item(entry);
    }
    if (node.onSelect) {
        onSelect(node.onSelect);
    }
    if (node.onOpen) {
        onOpen(node.onOpen);
    }
    if (node.onClose) {
        onClose(node.onClose);
    }
    return *this;
}

} // namespace bul
