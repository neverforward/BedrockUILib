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

/// A tabbed container: a strip of tab labels with a content area showing the
/// active pane's widget.
///
/// Clicking a tab (or using the arrow keys while the tab strip has focus)
/// switches the active pane. Tabs can be card-styled, placed on any side,
/// stretched, closed and added (`editable` / `closable` / `addable`). The pane
/// widgets of inactive tabs are kept alive but are not part of the live tree,
/// so focus, hover and pointer capture are released when switching away.
class BUL_API Tabs : public Widget {
public:
    enum class Type { Default, Card, BorderCard };
    enum class Position { Top, Right, Bottom, Left };
    enum class Edit { Add, Remove };

    using Event = std::function<void(std::string const&)>;
    using EditEvent = std::function<void(std::string const&, Edit)>;
    using BeforeLeave = std::function<bool(std::string const& next, std::string const& current)>;

    /// One tab and its pane content. `factory` builds the content on first
    /// activation (for `lazy` panes).
    struct Pane {
        std::string                              name{};
        std::string                              label{};
        std::unique_ptr<Widget>                  content{};
        std::function<std::unique_ptr<Widget>()> factory{};
        bool                                     disabled{};
        bool                                     closable{};
        bool                                     lazy{};
    };

    Tabs();

    static constexpr std::string_view kTypeName{"Tabs"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    Tabs&               type(Type value) noexcept;
    [[nodiscard]] Type  type() const noexcept { return mType; }

    Tabs&                  tabPosition(Position value) noexcept;
    [[nodiscard]] Position tabPosition() const noexcept { return mPosition; }

    /// The active tab's name (`v-model`); programmatic writes do not fire events.
    Tabs&                 active(std::string name);
    [[nodiscard]] std::string const& active() const noexcept { return mActive; }
    [[nodiscard]] std::string const& currentName() const noexcept { return mActive; }

    /// Preferred initial active tab, used when panes are added before an active
    /// tab was chosen explicitly (`default-value`).
    Tabs& defaultValue(std::string name) noexcept;
    [[nodiscard]] std::string const& defaultValue() const noexcept { return mDefaultValue; }

    Tabs&            closable(bool value) noexcept;
    [[nodiscard]] bool closable() const noexcept { return mClosable; }

    Tabs&            addable(bool value) noexcept;
    [[nodiscard]] bool addable() const noexcept { return mAddable; }

    /// Turns on both closing and adding tabs.
    Tabs&            editable(bool value) noexcept;
    [[nodiscard]] bool editable() const noexcept { return mEditable; }

    /// Tabs share the header's width (Top/Bottom) or height (Left/Right).
    Tabs&            stretch(bool value) noexcept;
    [[nodiscard]] bool stretch() const noexcept { return mStretch; }

    /// Called before switching to another tab; returning false keeps the
    /// current tab active.
    Tabs& beforeLeave(BeforeLeave callback);

    Tabs&          tabindex(int value) noexcept;
    [[nodiscard]] int tabindex() const noexcept { return mTabindex; }

    Tabs& onTabClick(Event callback);
    Tabs& onTabChange(Event callback);
    Tabs& onTabRemove(Event callback);
    Tabs& onTabAdd(Event callback);
    Tabs& onEdit(EditEvent callback);

    /// Adds a pane (a tab with optional content).
    Tabs& pane(Pane pane);
    Tabs& pane(std::string name, std::string label, std::unique_ptr<Widget> content = nullptr, bool disabled = false);

    /// Sets or replaces the content of an existing pane.
    Tabs& content(std::string const& name, std::unique_ptr<Widget> content);
    Tabs& content(std::string const& name, std::function<std::unique_ptr<Widget>()> factory);

    Tabs& tabClosable(std::string const& name, bool value);
    Tabs& label(std::string const& name, std::string label);

    /// Removes a pane by name; an active pane hands activity to its neighbour.
    Tabs& remove(std::string const& name);

    [[nodiscard]] std::size_t count() const noexcept { return mTabs.size(); }

    [[nodiscard]] Size measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void               layout(Rect const& outer, Theme const&, Canvas const&) override;
    void               paintContent(Canvas&, Theme const&) const override;
    [[nodiscard]] Widget* hitTest(Point point) override;
    void               setPointer(Point point) override;
    void               setHovered(bool hovered) override;
    void               activateAt(Point point) override;
    bool               key(KeyStroke const& stroke) override;
    [[nodiscard]] bool focusable() const noexcept override { return true; }
    [[nodiscard]] bool interactive() const noexcept override { return !mTabs.empty(); }
    void               setControlState(ControlState const& state) override;
    [[nodiscard]] std::vector<Widget*> children() const override;
    void               collectFocusables(std::vector<Widget*>& out) override;
    void               collectOverlays(std::vector<Widget*>& out) override;
    [[nodiscard]] bool wheel(Point point, float delta) override;
    [[nodiscard]] bool wheelX(Point point, float delta) override;

private:
    struct Tab {
        std::string                              name{};
        std::string                              label{};
        std::unique_ptr<Widget>                  content{};
        std::function<std::unique_ptr<Widget>()> factory{};
        bool                                     disabled{};
        bool                                     closable{};
        bool                                     lazy{};
        Rect                                     rect{};      // header hit rect
        Rect                                     closeRect{}; // close button hit rect (empty when hidden)
    };

    [[nodiscard]] Tab const*         findTab(std::string const& name) const;
    [[nodiscard]] Tab*               findTab(std::string const& name);
    [[nodiscard]] bool               effectiveClosable(Tab const& tab) const noexcept;
    [[nodiscard]] bool               effectiveAddable() const noexcept { return mEditable || mAddable; }
    void                             ensureContent(Tab& tab);
    void                             updateActivePane();
    void                             setActiveTab(std::string const& name, bool fire);
    [[nodiscard]] bool               beforeLeaveAllows(std::string const& next) const;
    void                             switchRelative(int direction);
    [[nodiscard]] std::string        makeNewTabName();
    void                             addAutoTab();
    void                             removeTab(std::string const& name);
    void                             buildGeometry(Theme const& theme, Canvas const& canvas);
    [[nodiscard]] float              itemWidth(Tab const& tab, Theme const& theme, Canvas const& canvas) const;
    [[nodiscard]] float              headerHeight(Theme const& theme, Canvas const& canvas) const;

    Type                   mType{Type::Default};
    Position               mPosition{Position::Top};
    std::string            mActive{};
    std::string            mDefaultValue{};
    bool                   mActiveChosen{};
    bool                   mClosable{};
    bool                   mAddable{};
    bool                   mEditable{};
    bool                   mStretch{};
    int                    mTabindex{};
    BeforeLeave            mBeforeLeave{};
    Event                  mOnTabClick{};
    Event                  mOnTabChange{};
    Event                  mOnTabRemove{};
    Event                  mOnTabAdd{};
    EditEvent              mOnEdit{};
    std::vector<Tab>       mTabs{};
    int                    mNextTab{1};
    Rect                   mHeaderRect{};
    Rect                   mContentBox{};
    Rect                   mPaneRect{};
    Rect                   mAddRect{};
    Rect                   mIndicator{};
    bool                   mHasIndicator{};
    Point                  mPointer{};
    bool                   mPointerSet{};
    ControlState           mState{};
};

} // namespace bul
