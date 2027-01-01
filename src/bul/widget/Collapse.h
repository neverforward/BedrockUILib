#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "bul/Color.h"
#include "bul/widget/Widget.h"

namespace bul {

/// A stack of collapsible panels: each item is a header row with a chevron and
/// an optional content widget that is shown while the item is expanded.
///
/// Clicking a header (or Enter / Space while it has keyboard focus) toggles its
/// panel. In accordion mode at most one item is expanded at a time. Collapsed
/// content widgets stay alive but are detached from the widget tree, so focus,
/// hover and pointer capture are released while they are hidden.
class BUL_API Collapse : public Widget {
public:
    /// Which side of a header the expand indicator (chevron or custom icon) sits on.
    enum class IconPosition { Left, Right };

    using ChangeEvent    = std::function<void(std::vector<std::string> const&)>;
    using BeforeCollapse = std::function<bool(std::vector<std::string> const& next, std::vector<std::string> const& current)>;

    /// One collapsible panel. `icon` is a custom indicator drawn in place of
    /// the chevron when non-empty.
    struct Item {
        std::string             name{};
        std::string             title{};
        std::unique_ptr<Widget> content{};
        std::string             icon{};
        bool                    disabled{};
    };

    Collapse();

    static constexpr std::string_view kTypeName{"Collapse"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    /// Accordion mode: only one item can be expanded at a time.
    Collapse&          accordion(bool value) noexcept;
    [[nodiscard]] bool accordion() const noexcept { return mAccordion; }

    Collapse&                  expandIconPosition(IconPosition value) noexcept;
    [[nodiscard]] IconPosition expandIconPosition() const noexcept { return mIconPosition; }

    /// The expanded item names (`model-value`). In accordion mode at most one
    /// name is kept. Programmatic writes do not fire events.
    Collapse&                                     activeNames(std::vector<std::string> names);
    Collapse&                                     setActiveNames(std::vector<std::string> names);
    [[nodiscard]] std::vector<std::string> const& activeNames() const noexcept { return mActive; }

    /// Called before a click or key changes the expanded set; returning false
    /// keeps the current state. Receives the proposed and the current names.
    Collapse& beforeCollapse(BeforeCollapse callback);

    /// Fires after the expanded set changed.
    Collapse& onChange(ChangeEvent callback);

    /// Adds an item from a struct: `name`, `title`, `content`, `icon`, `disabled`.
    Collapse& item(Item item);
    Collapse& item(std::string name, std::string title, std::unique_ptr<Widget> content = nullptr, bool disabled = false);

    Collapse& title(std::string const& name, std::string title);
    Collapse& content(std::string const& name, std::unique_ptr<Widget> content);
    Collapse& icon(std::string const& name, std::string icon);
    Collapse& disabled(std::string const& name, bool value);

    /// Removes an item by name; its name is dropped from the active list.
    Collapse& remove(std::string const& name);

    [[nodiscard]] std::size_t count() const noexcept { return mItems.size(); }
    [[nodiscard]] bool        isActive(std::string const& name) const;

    [[nodiscard]] Size   measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void                 layout(Rect const& outer, Theme const&, Canvas const&) override;
    void                 paintContent(Canvas&, Theme const&) const override;
    [[nodiscard]] Widget* hitTest(Point point) override;
    void                 setPointer(Point point) override;
    void                 setHovered(bool hovered) override;
    void                 activateAt(Point point) override;
    bool                 key(KeyStroke const& stroke) override;
    void                 setFocused(bool focused) override;
    [[nodiscard]] bool   focusable() const noexcept override;
    [[nodiscard]] bool   interactive() const noexcept override { return !mItems.empty(); }
    void                 setControlState(ControlState const& state) override;
    [[nodiscard]] std::vector<Widget*> children() const override;
    void                               collectFocusables(std::vector<Widget*>& out) override;
    void                               collectOverlays(std::vector<Widget*>& out) override;
    [[nodiscard]] bool                 wheel(Point point, float delta) override;
    [[nodiscard]] bool                 wheelX(Point point, float delta) override;

private:
    struct Entry {
        std::string             name{};
        std::string             title{};
        std::unique_ptr<Widget> content{};
        std::string             icon{};
        bool                    disabled{};
        Rect                    headerRect{};
        Rect                    contentRect{};
        Rect                    itemRect{};
    };

    [[nodiscard]] Entry const* findEntry(std::string const& name) const;
    [[nodiscard]] Entry*       findEntry(std::string const& name);
    [[nodiscard]] bool         containsName(std::vector<std::string> const& names, std::string const& name) const;
    [[nodiscard]] bool         anyEnabled() const noexcept;
    [[nodiscard]] int          firstEnabled() const noexcept;
    void                       normalizeActive();
    void                       updateParents();
    void                       toggleAt(std::size_t index);
    void                       buildGeometry(Theme const& theme, Canvas const& canvas);
    [[nodiscard]] float        headerHeight(Theme const& theme, Canvas const& canvas) const;
    [[nodiscard]] float        iconSlotWidth(Entry const& entry, Theme const& theme, Canvas const& canvas) const;

    bool                       mAccordion{};
    IconPosition               mIconPosition{IconPosition::Right};
    std::vector<std::string>   mActive{};
    BeforeCollapse             mBeforeCollapse{};
    ChangeEvent                mOnChange{};
    std::vector<Entry>         mItems{};
    Point                      mPointer{};
    bool                       mPointerSet{};
    bool                       mFocused{};
    bool                       mFocusVisible{};
    int                        mFocusIndex{-1};
    ControlState               mState{};
};

} // namespace bul
