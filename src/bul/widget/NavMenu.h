#pragma once

#include <chrono>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "bul/Color.h"
#include "bul/widget/Widget.h"

namespace bul {

class Router;

namespace spec {
struct NavMenu;
}

/// One entry of a navigation menu.
///
/// - an item with children is a submenu (its `index` opens and closes it);
/// - an item with children and an empty `index` is a group: its title is shown
///   above its children and is not selectable;
/// - anything else is a leaf item, selected by `index`.
struct BUL_API NavMenuItem {
    std::string index{};
    std::string title{};
    /// Optional short glyph drawn before the title (and alone when collapsed).
    std::string icon{};
    /// Path handed to the attached `Router` in router mode; `index` when empty.
    std::string              route{};
    bool                     disabled{};
    std::vector<NavMenuItem> children{};

    [[nodiscard]] bool isSubMenu() const noexcept { return !index.empty() && !children.empty(); }
    [[nodiscard]] bool isGroup() const noexcept { return index.empty() && !children.empty(); }
    [[nodiscard]] bool isLeaf() const noexcept { return children.empty(); }
};

/// A navigation menu: a vertical list or a horizontal bar of items, groups and
/// submenus.
///
/// Vertical menus expand submenus inline when clicked; horizontal menus (and a
/// collapsed vertical menu) open submenus as overlay popups, on hover or click
/// according to `trigger`. While a popup is open the menu claims the pointer, so
/// a click outside closes it instead of reaching the control behind it.
class BUL_API NavMenu : public Widget {
public:
    enum class Mode { Vertical, Horizontal };
    enum class Trigger { Hover, Click };

    /// Fired with the item's index and its index path (root first, the item's
    /// own index last).
    using Event = std::function<void(std::string const&, std::vector<std::string> const&)>;

    NavMenu();

    static constexpr std::string_view kTypeName{"NavMenu"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    NavMenu&           mode(Mode value) noexcept;
    [[nodiscard]] Mode mode() const noexcept { return mMode; }

    /// Collapses a vertical menu to its icons (or first characters). Ignored for
    /// horizontal menus.
    NavMenu&           collapse(bool value) noexcept;
    [[nodiscard]] bool collapse() const noexcept { return mCollapse; }

    NavMenu& background(Rgba color) noexcept;
    NavMenu& textColor(Rgba color) noexcept;
    NavMenu& activeTextColor(Rgba color) noexcept;

    /// The selected item; programmatic writes do not fire `onSelect`.
    NavMenu&                         active(std::string index);
    [[nodiscard]] std::string const& active() const noexcept { return mActive; }

    /// Programmatically opened submenus (and the popup path in popup modes).
    NavMenu&                                      opened(std::vector<std::string> indices);
    [[nodiscard]] std::vector<std::string> const& opened() const noexcept { return mOpened; }

    /// Keeps only one submenu open at a time.
    NavMenu&           uniqueOpened(bool value) noexcept;
    [[nodiscard]] bool uniqueOpened() const noexcept { return mUniqueOpened; }

    /// What opens a submenu popup in horizontal / collapsed mode.
    NavMenu&              trigger(Trigger value) noexcept;
    [[nodiscard]] Trigger trigger() const noexcept { return mTrigger; }

    /// Hover mode only: how long a popup (or nested popup) waits before closing
    /// after the pointer leaves it, so the pointer can cross the gap between an
    /// item and its popup. Defaults to 0.3 seconds; 0 closes immediately.
    NavMenu&            hideDelay(float seconds) noexcept;
    [[nodiscard]] float hideDelay() const noexcept { return mHideDelay; }

    /// Router mode: selecting an item navigates the attached router to the
    /// item's `route` (or its `index`).
    NavMenu&           router(bool value) noexcept;
    [[nodiscard]] bool router() const noexcept { return mRouter; }
    NavMenu&           attachRouter(Router& router) noexcept;

    /// Accepted for API compatibility; collapsing happens immediately.
    NavMenu&           collapseTransition(bool value) noexcept;
    [[nodiscard]] bool collapseTransition() const noexcept { return mCollapseTransition; }

    /// Expands or collapses one submenu by index, firing onOpen / onClose.
    NavMenu& open(std::string const& index);
    NavMenu& close(std::string const& index);

    NavMenu& onSelect(Event callback);
    NavMenu& onOpen(Event callback);
    NavMenu& onClose(Event callback);

    /// Adds one entry (item, submenu or group).
    NavMenu& item(NavMenuItem entry);
    NavMenu&
    item(std::string index, std::string title, std::string icon = {}, bool disabled = false, std::string route = {});
    NavMenu& subMenu(NavMenuItem submenu);
    NavMenu& group(std::string title, std::vector<NavMenuItem> items = {});

    /// Applies a spec node; the spec layer calls this so the mapping lives here.
    NavMenu& apply(spec::NavMenu const& node);

    [[nodiscard]] Size    measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void                  layout(Rect const& outer, Theme const&, Canvas const&) override;
    void                  paintContent(Canvas&, Theme const&) const override;
    void                  paintOverlayContent(Canvas&, Theme const&) const override;
    void                  collectOverlays(std::vector<Widget*>& out) override;
    [[nodiscard]] Widget* overlayHitTest(Point point) override;
    void                  dismissOverlay() override;
    void                  setHovered(bool hovered) override;
    void                  setPointer(Point point) override;
    void                  activateAt(Point point) override;
    [[nodiscard]] bool    interactive() const noexcept override { return true; }
    [[nodiscard]] bool    focusable() const noexcept override { return false; }
    void                  setControlState(ControlState const& state) override { mState = state; }
    [[nodiscard]] bool    state(std::string_view name) const override;

private:
    struct Row {
        Rect                     rect{};
        std::string              index{};
        std::string              title{};
        std::string              icon{};
        std::vector<std::string> path{};
        bool                     group{};
        bool                     submenu{};
        bool                     disabled{};
        bool                     active{};
        bool                     expanded{};
        int                      depth{};
    };

    struct Popup {
        Rect             rect{};
        std::vector<Row> rows{};
        /// Submenu indices that open this popup (the popup's own path).
        std::vector<std::string> path{};
    };

    void                             buildRows(Theme const& theme, Canvas const& canvas);
    void                             buildPopups(Theme const& theme, Canvas const& canvas);
    void                             paintRow(Canvas& canvas, Theme const& theme, Row const& row, bool popupRow) const;
    void                             updateHoverPath();
    void                             setPopupPath(std::vector<std::string> const& next);
    void                             clearPendingClose() noexcept;
    void                             select(std::string const& index, std::vector<std::string> const& path);
    void                             toggleInline(std::string const& index, std::vector<std::string> const& path);
    [[nodiscard]] NavMenuItem const* findItemByIndex(std::string const& index) const;
    [[nodiscard]] NavMenuItem const* findItemByPath(std::vector<std::string> const& path) const;
    [[nodiscard]] std::vector<std::string> findPathOf(std::string const& index, bool& found) const;
    [[nodiscard]] Row const*               rowAt(Point point) const;
    [[nodiscard]] float                    verticalWidth(Theme const& theme, Canvas const& canvas) const;
    [[nodiscard]] float                    verticalHeight(Theme const& theme, Canvas const& canvas) const;
    [[nodiscard]] float                    horizontalWidth(Theme const& theme, Canvas const& canvas) const;
    [[nodiscard]] float itemContentWidth(NavMenuItem const& item, Theme const& theme, Canvas const& canvas) const;

    Mode                                  mMode{Mode::Vertical};
    bool                                  mCollapse{};
    std::optional<Rgba>                   mBackground{};
    std::optional<Rgba>                   mTextColor{};
    std::optional<Rgba>                   mActiveTextColor{};
    std::string                           mActive{};
    std::vector<std::string>              mOpened{};
    bool                                  mUniqueOpened{};
    Trigger                               mTrigger{Trigger::Hover};
    float                                 mHideDelay{0.3f};
    bool                                  mPendingClose{};
    std::vector<std::string>              mPendingPath{};
    std::chrono::steady_clock::time_point mPendingDeadline{};
    bool                                  mRouter{};
    Router*                               mRouterPtr{};
    bool                                  mCollapseTransition{true};
    Event                                 mOnSelect{};
    Event                                 mOnOpen{};
    Event                                 mOnClose{};
    std::vector<NavMenuItem>              mItems{};
    std::vector<Row>                      mRows{};
    std::vector<Popup>                    mPopups{};
    std::vector<std::string>              mPopupPath{};
    std::vector<std::string>              mHoverPath{};
    Point                                 mPointer{};
    bool                                  mHovered{};
    ControlState                          mState{};
};

} // namespace bul
