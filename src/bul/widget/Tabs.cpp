#include "bul/widget/Tabs.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "bul/Theme.h"

namespace bul {

namespace {

constexpr float kPadX       = 14.f;
constexpr float kPadY       = 6.f;
constexpr float kRowMin     = 24.f;
constexpr float kIconGap    = 3.f;
constexpr float kCloseSize  = 6.f;
constexpr float kAddSize    = 6.f;
constexpr float kContentGap = 6.f;
constexpr float kContentPad = 8.f;

void drawCloseMark(Canvas& canvas, Rect const& rect, Rgba color) {
    float const x0 = rect.x + 1.f;
    float const y0 = rect.y + 1.f;
    float const x1 = rect.right() - 1.f;
    float const y1 = rect.bottom() - 1.f;
    int const   steps = std::max(1, static_cast<int>(std::ceil(std::max(x1 - x0, y1 - y0))));
    for (int i = 0; i <= steps; ++i) {
        float const t = static_cast<float>(i) / static_cast<float>(steps);
        float const x = x0 + (x1 - x0) * t;
        float const y = y0 + (y1 - y0) * t;
        canvas.fill({x - 0.6f, y - 0.6f, 1.2f, 1.2f}, color, 1.f);
        canvas.fill({x - 0.6f, (y0 + y1) - y - 0.6f, 1.2f, 1.2f}, color, 1.f);
    }
}

void drawPlusMark(Canvas& canvas, Rect const& rect, Rgba color) {
    float const cx = rect.x + rect.width * 0.5f;
    float const cy = rect.y + rect.height * 0.5f;
    canvas.fill({cx - kAddSize * 0.5f, cy - 0.75f, kAddSize, 1.5f}, color, 1.f);
    canvas.fill({cx - 0.75f, cy - kAddSize * 0.5f, 1.5f, kAddSize}, color, 1.f);
}

void drawRectBorder(Canvas& canvas, Rect const& rect, Rgba color, bool top, bool right, bool bottom, bool left) {
    if (top) {
        canvas.fill({rect.x, rect.y, rect.width, 1.f}, color, 1.f);
    }
    if (bottom) {
        canvas.fill({rect.x, rect.bottom() - 1.f, rect.width, 1.f}, color, 1.f);
    }
    if (left) {
        canvas.fill({rect.x, rect.y, 1.f, rect.height}, color, 1.f);
    }
    if (right) {
        canvas.fill({rect.right() - 1.f, rect.y, 1.f, rect.height}, color, 1.f);
    }
}

} // namespace

Tabs::Tabs() = default;

Tabs& Tabs::type(Type value) noexcept {
    mType = value;
    return *this;
}

Tabs& Tabs::tabPosition(Position value) noexcept {
    mPosition = value;
    return *this;
}

Tabs& Tabs::active(std::string name) {
    mActiveChosen = true;
    if (mActive != name) {
        mActive = std::move(name);
        if (Tab* tab = findTab(mActive); tab != nullptr) {
            ensureContent(*tab);
        }
        updateActivePane();
    }
    return *this;
}

Tabs& Tabs::defaultValue(std::string name) noexcept {
    mDefaultValue = std::move(name);
    return *this;
}

Tabs& Tabs::closable(bool value) noexcept {
    mClosable = value;
    return *this;
}

Tabs& Tabs::addable(bool value) noexcept {
    mAddable = value;
    return *this;
}

Tabs& Tabs::editable(bool value) noexcept {
    mEditable = value;
    return *this;
}

Tabs& Tabs::stretch(bool value) noexcept {
    mStretch = value;
    return *this;
}

Tabs& Tabs::beforeLeave(BeforeLeave callback) {
    mBeforeLeave = std::move(callback);
    return *this;
}

Tabs& Tabs::tabindex(int value) noexcept {
    mTabindex = value;
    return *this;
}

Tabs& Tabs::onTabClick(Event callback) {
    mOnTabClick = std::move(callback);
    return *this;
}

Tabs& Tabs::onTabChange(Event callback) {
    mOnTabChange = std::move(callback);
    return *this;
}

Tabs& Tabs::onTabRemove(Event callback) {
    mOnTabRemove = std::move(callback);
    return *this;
}

Tabs& Tabs::onTabAdd(Event callback) {
    mOnTabAdd = std::move(callback);
    return *this;
}

Tabs& Tabs::onEdit(EditEvent callback) {
    mOnEdit = std::move(callback);
    return *this;
}

Tabs::Tab const* Tabs::findTab(std::string const& name) const {
    for (auto const& tab : mTabs) {
        if (tab.name == name) {
            return &tab;
        }
    }
    return nullptr;
}

Tabs::Tab* Tabs::findTab(std::string const& name) {
    for (auto& tab : mTabs) {
        if (tab.name == name) {
            return &tab;
        }
    }
    return nullptr;
}

bool Tabs::effectiveClosable(Tab const& tab) const noexcept { return mEditable || mClosable || tab.closable; }

void Tabs::ensureContent(Tab& tab) {
    if (!tab.content && tab.factory) {
        tab.content = tab.factory();
    }
}

void Tabs::updateActivePane() {
    for (auto& tab : mTabs) {
        if (tab.content != nullptr) {
            tab.content->setParent(tab.name == mActive ? this : nullptr);
        }
    }
}

Tabs& Tabs::pane(Pane source) {
    if (source.name.empty() || findTab(source.name) != nullptr) {
        return *this;
    }
    Tab tab;
    tab.name     = source.name;
    tab.label    = source.label.empty() ? source.name : source.label;
    tab.content  = std::move(source.content);
    tab.factory  = std::move(source.factory);
    tab.disabled = source.disabled;
    tab.closable = source.closable;
    tab.lazy     = source.lazy;
    if (tab.lazy && !tab.content && tab.factory) {
        // Created on first activation.
    } else if (!tab.content && tab.factory) {
        tab.content = tab.factory();
    }
    mTabs.push_back(std::move(tab));

    if (!mActiveChosen || mActive.empty()) {
        if (!mDefaultValue.empty()) {
            if (mActive.empty() && mTabs.back().name == mDefaultValue) {
                mActive = mDefaultValue;
            }
        } else if (mActive.empty()) {
            mActive = mTabs.back().name;
        }
    }
    if (Tab* activeTab = findTab(mActive); activeTab != nullptr) {
        ensureContent(*activeTab);
    }
    updateActivePane();
    return *this;
}

Tabs& Tabs::pane(std::string name, std::string label, std::unique_ptr<Widget> content, bool disabled) {
    Pane p;
    p.name     = std::move(name);
    p.label    = std::move(label);
    p.content  = std::move(content);
    p.disabled = disabled;
    return pane(std::move(p));
}

Tabs& Tabs::content(std::string const& name, std::unique_ptr<Widget> content) {
    if (Tab* tab = findTab(name); tab != nullptr) {
        tab->content = std::move(content);
        tab->factory = {};
        updateActivePane();
    }
    return *this;
}

Tabs& Tabs::content(std::string const& name, std::function<std::unique_ptr<Widget>()> factory) {
    if (Tab* tab = findTab(name); tab != nullptr) {
        tab->factory = std::move(factory);
    }
    return *this;
}

Tabs& Tabs::tabClosable(std::string const& name, bool value) {
    if (Tab* tab = findTab(name); tab != nullptr) {
        tab->closable = value;
    }
    return *this;
}

Tabs& Tabs::label(std::string const& name, std::string label) {
    if (Tab* tab = findTab(name); tab != nullptr) {
        tab->label = std::move(label);
    }
    return *this;
}

Tabs& Tabs::remove(std::string const& name) {
    removeTab(name);
    return *this;
}

bool Tabs::beforeLeaveAllows(std::string const& next) const {
    if (next == mActive) {
        return false;
    }
    if (mBeforeLeave && !mBeforeLeave(next, mActive)) {
        return false;
    }
    return true;
}

void Tabs::setActiveTab(std::string const& name, bool fire) {
    Tab* tab = findTab(name);
    if (tab == nullptr) {
        return;
    }
    if (name == mActive) {
        return;
    }
    mActive       = name;
    mActiveChosen = true;
    ensureContent(*tab);
    updateActivePane();
    if (fire && mOnTabChange) {
        mOnTabChange(mActive);
    }
}

void Tabs::switchRelative(int direction) {
    int const count = static_cast<int>(mTabs.size());
    if (count == 0) {
        return;
    }
    int current = -1;
    for (int i = 0; i < count; ++i) {
        if (mTabs[static_cast<std::size_t>(i)].name == mActive) {
            current = i;
            break;
        }
    }
    for (int attempt = 0; attempt < count; ++attempt) {
        current = ((current + direction) % count + count) % count;
        Tab const& candidate = mTabs[static_cast<std::size_t>(current)];
        if (!candidate.disabled) {
            if (beforeLeaveAllows(candidate.name)) {
                setActiveTab(candidate.name, true);
            }
            return;
        }
    }
}

std::string Tabs::makeNewTabName() {
    for (;;) {
        std::string candidate = "tab-" + std::to_string(mNextTab++);
        if (findTab(candidate) == nullptr) {
            return candidate;
        }
    }
}

void Tabs::addAutoTab() {
    Pane p;
    p.name  = makeNewTabName();
    p.label = "New Tab";
    std::string const name = p.name;
    pane(std::move(p));
    if (mActive != name) {
        setActiveTab(name, true);
    }
    if (mOnTabAdd) {
        mOnTabAdd(name);
    }
    if (mOnEdit) {
        mOnEdit(name, Edit::Add);
    }
}

void Tabs::removeTab(std::string const& name) {
    auto const it = std::find_if(mTabs.begin(), mTabs.end(), [&](Tab const& tab) { return tab.name == name; });
    if (it == mTabs.end()) {
        return;
    }
    std::size_t const index    = static_cast<std::size_t>(it - mTabs.begin());
    bool const        wasActive = it->name == mActive;
    std::string       neighbour{};
    if (wasActive && mTabs.size() > 1) {
        // Prefer the next tab, then walk back to the previous one.
        for (std::size_t i = index + 1; i < mTabs.size(); ++i) {
            if (!mTabs[i].disabled) {
                neighbour = mTabs[i].name;
                break;
            }
        }
        if (neighbour.empty()) {
            for (std::size_t i = index; i > 0; --i) {
                if (!mTabs[i - 1].disabled) {
                    neighbour = mTabs[i - 1].name;
                    break;
                }
            }
        }
    }
    if (it->content != nullptr) {
        it->content->setParent(nullptr);
    }
    mTabs.erase(it);
    if (wasActive) {
        mActive = neighbour;
        if (Tab* tab = findTab(mActive); tab != nullptr) {
            ensureContent(*tab);
        }
        updateActivePane();
    }
    if (mOnTabRemove) {
        mOnTabRemove(name);
    }
    if (mOnEdit) {
        mOnEdit(name, Edit::Remove);
    }
    if (wasActive && !mActive.empty() && mOnTabChange) {
        mOnTabChange(mActive);
    }
}

float Tabs::headerHeight(Theme const& theme, Canvas const& canvas) const {
    return std::max(kRowMin, canvas.lineHeight(theme.fontScale) + 2.f * kPadY);
}

float Tabs::itemWidth(Tab const& tab, Theme const& theme, Canvas const& canvas) const {
    float width = canvas.textWidth(tab.label, theme.fontScale) + 2.f * kPadX;
    if (effectiveClosable(tab) && !tab.disabled) {
        width += kIconGap + kCloseSize;
    }
    return width;
}

Size Tabs::measureContent(float availableWidth, Theme const& theme, Canvas const& canvas) const {
    if (mTabs.empty()) {
        return {mMargin.horizontal(), mMargin.vertical()};
    }
    float const rowH  = headerHeight(theme, canvas);
    float const addW  = effectiveAddable() ? (2.f * kPadX + kAddSize) : 0.f;
    float       maxW  = 0.f;
    float       sumW  = 0.f;
    for (auto const& tab : mTabs) {
        float const w = itemWidth(tab, theme, canvas);
        maxW          = std::max(maxW, w);
        sumW += w;
    }
    float const pad       = mType == Type::Default ? 0.f : kContentPad;
    Size        contentSz{};
    if (Tab const* activeTab = findTab(mActive); activeTab != nullptr && activeTab->content != nullptr) {
        float const headerW = std::max(maxW, addW);
        float       avail   = 0.f;
        if (availableWidth > 0.f) {
            if (mPosition == Position::Left || mPosition == Position::Right) {
                avail = std::max(availableWidth - headerW - kContentGap - 2.f * pad, 0.f);
            } else {
                avail = std::max(availableWidth - 2.f * pad, 0.f);
            }
        }
        contentSz = activeTab->content->measure(avail, theme, canvas);
    }
    float const contentW = contentSz.width + 2.f * pad;
    float const contentH = contentSz.height + 2.f * pad;
    float       width    = 0.f;
    float       height   = 0.f;
    if (mPosition == Position::Top || mPosition == Position::Bottom) {
        width  = std::max(sumW + addW, contentW);
        height = rowH + (mType == Type::Default ? kContentGap : 0.f) + contentH;
    } else {
        float const navW    = std::max(maxW, addW);
        float const navH    = static_cast<float>(mTabs.size()) * rowH + (effectiveAddable() ? rowH : 0.f);
        width               = navW + (mType == Type::Default ? kContentGap : 0.f) + contentW;
        height              = std::max(navH, contentH);
    }
    return {width + mMargin.horizontal(), height + mMargin.vertical()};
}

void Tabs::setControlState(ControlState const& state) {
    mState = state;
    if (Tab* tab = findTab(mActive); tab != nullptr && tab->content != nullptr) {
        tab->content->setControlState(state);
    }
}

void Tabs::buildGeometry(Theme const& theme, Canvas const& canvas) {
    mHeaderRect  = {};
    mContentBox  = {};
    mPaneRect    = {};
    mAddRect     = {};
    mIndicator   = {};
    mHasIndicator = false;
    if (mTabs.empty()) {
        return;
    }
    float const   scale = theme.fontScale;
    float const   rowH  = headerHeight(theme, canvas);
    float const   lineH = canvas.lineHeight(scale);
    bool const    addable = effectiveAddable();
    float const   addW    = addable ? (2.f * kPadX + kAddSize) : 0.f;
    float         maxW    = 0.f;
    for (auto const& tab : mTabs) {
        maxW = std::max(maxW, itemWidth(tab, theme, canvas));
    }
    float const pad    = mType == Type::Default ? 0.f : kContentPad;
    float const frame  = mType == Type::BorderCard ? 1.f : 0.f;
    float const gap    = mType == Type::Default ? kContentGap : 0.f;
    Rect const  b      = mBounds;
    bool const  horizontal = mPosition == Position::Top || mPosition == Position::Bottom;

    if (horizontal) {
        float const headerH = rowH;
        float const headerX = mType == Type::BorderCard ? b.x + 1.f : b.x;
        float const headerW = mType == Type::BorderCard ? std::max(b.width - 2.f, 0.f) : b.width;
        float const headerY =
            mPosition == Position::Top ? (mType == Type::BorderCard ? b.y + 1.f : b.y) : (mType == Type::BorderCard ? b.bottom() - 1.f - headerH : b.bottom() - headerH);
        mHeaderRect = {headerX, headerY, headerW, headerH};
        float const contentY = mPosition == Position::Top ? headerY + headerH + gap : (mType == Type::BorderCard ? b.y + 1.f : b.y);
        float const contentH = std::max(b.height - headerH - gap - 2.f * frame, 0.f);
        mContentBox          = {headerX, contentY, headerW, contentH};

        std::size_t const n    = mTabs.size();
        float const       unit = mStretch && headerW > 0.f ? headerW / static_cast<float>(n + (addable ? 1 : 0)) : 0.f;
        float             x    = headerX;
        for (auto& tab : mTabs) {
            float const w = unit > 0.f ? unit : itemWidth(tab, theme, canvas);
            tab.rect      = {x, headerY, w, rowH};
            x += w;
        }
        mAddRect = addable ? Rect{x, headerY, unit > 0.f ? unit : addW, rowH} : Rect{};
    } else {
        float const navW  = std::max(maxW, addW);
        float const navX  = mPosition == Position::Left ? b.x + frame : b.right() - frame - navW;
        float const navH  = std::max(b.height - 2.f * frame, 0.f);
        mHeaderRect       = {navX, b.y + frame, navW, navH};
        float const contentX = mPosition == Position::Left ? navX + navW + gap : b.x + frame;
        float const contentW = std::max(b.width - navW - gap - 2.f * frame, 0.f);
        mContentBox          = {contentX, b.y + frame, contentW, navH};

        std::size_t const n    = mTabs.size();
        float const       unit = mStretch && navH > 0.f ? navH / static_cast<float>(n + (addable ? 1 : 0)) : 0.f;
        float             y    = mHeaderRect.y;
        for (auto& tab : mTabs) {
            float const h = unit > 0.f ? unit : rowH;
            tab.rect      = {navX, y, navW, h};
            y += h;
        }
        mAddRect = addable ? Rect{navX, y, navW, unit > 0.f ? unit : rowH} : Rect{};
    }

    mPaneRect = mContentBox.inset(pad, pad);

    // Close buttons: placed per position; stored for painting and hit testing.
    for (auto& tab : mTabs) {
        tab.closeRect = {};
        if (!effectiveClosable(tab) || tab.disabled) {
            continue;
        }
        float const labelW = canvas.textWidth(tab.label, scale);
        float const cy     = tab.rect.y + (tab.rect.height - kCloseSize) * 0.5f;
        if (mPosition == Position::Top || mPosition == Position::Bottom) {
            float const contentW = labelW + kIconGap + kCloseSize;
            float const startX   = tab.rect.x + (tab.rect.width - contentW) * 0.5f;
            tab.closeRect        = {startX + labelW + kIconGap, cy, kCloseSize, kCloseSize};
        } else if (mPosition == Position::Left) {
            tab.closeRect = {tab.rect.right() - kPadX - kCloseSize, cy, kCloseSize, kCloseSize};
        } else {
            tab.closeRect = {tab.rect.x + kPadX + labelW + kIconGap, cy, kCloseSize, kCloseSize};
        }
    }

    if (mType == Type::Default) {
        if (Tab const* activeTab = findTab(mActive); activeTab != nullptr) {
            mHasIndicator = true;
            if (mPosition == Position::Top) {
                mIndicator = {activeTab->rect.x, mHeaderRect.bottom() - 2.f, activeTab->rect.width, 2.f};
            } else if (mPosition == Position::Bottom) {
                mIndicator = {activeTab->rect.x, mHeaderRect.y, activeTab->rect.width, 2.f};
            } else if (mPosition == Position::Left) {
                mIndicator = {mHeaderRect.right() - 2.f, activeTab->rect.y, 2.f, activeTab->rect.height};
            } else {
                mIndicator = {mHeaderRect.x, activeTab->rect.y, 2.f, activeTab->rect.height};
            }
        }
    }
    (void)lineH;
}

void Tabs::layout(Rect const& outer, Theme const& theme, Canvas const& canvas) {
    Widget::layout(outer, theme, canvas);
    buildGeometry(theme, canvas);
    if (Tab* tab = findTab(mActive); tab != nullptr && tab->content != nullptr) {
        tab->content->layout(mPaneRect, theme, canvas);
    }
}

void Tabs::setPointer(Point point) {
    mPointer    = point;
    mPointerSet = true;
}

void Tabs::setHovered(bool hovered) {
    // Moving onto a non-interactive widget in the active pane makes the host
    // stop calling setPointer here; drop the stored pointer so tab hover ends.
    if (!hovered) {
        mPointerSet = false;
    }
}

Widget* Tabs::hitTest(Point point) {
    if (!displayed() || !mBounds.contains(point)) {
        return nullptr;
    }
    if (mHeaderRect.contains(point) || mAddRect.contains(point)) {
        return this;
    }
    if (mPaneRect.contains(point)) {
        if (Tab* tab = findTab(mActive); tab != nullptr && tab->content != nullptr) {
            if (Widget* hit = tab->content->hitTest(point)) {
                return hit;
            }
        }
    }
    return this;
}

std::vector<Widget*> Tabs::children() const {
    if (Tab const* tab = findTab(mActive); tab != nullptr && tab->content != nullptr) {
        return {tab->content.get()};
    }
    return {};
}

void Tabs::collectFocusables(std::vector<Widget*>& out) {
    if (!displayed()) {
        return;
    }
    if (focusable() && interactive()) {
        out.push_back(this);
    }
    if (Tab* tab = findTab(mActive); tab != nullptr && tab->content != nullptr) {
        tab->content->collectFocusables(out);
    }
}

void Tabs::collectOverlays(std::vector<Widget*>& out) {
    if (Tab* tab = findTab(mActive); tab != nullptr && tab->content != nullptr) {
        tab->content->collectOverlays(out);
    }
}

bool Tabs::wheel(Point point, float delta) {
    if (!displayed() || !mBounds.contains(point)) {
        return false;
    }
    if (Tab* tab = findTab(mActive); tab != nullptr && tab->content != nullptr && mPaneRect.contains(point)) {
        return tab->content->wheel(point, delta);
    }
    return false;
}

bool Tabs::wheelX(Point point, float delta) {
    if (!displayed() || !mBounds.contains(point)) {
        return false;
    }
    if (Tab* tab = findTab(mActive); tab != nullptr && tab->content != nullptr && mPaneRect.contains(point)) {
        return tab->content->wheelX(point, delta);
    }
    return false;
}

void Tabs::activateAt(Point point) {
    if (mTabs.empty()) {
        return;
    }
    // Close buttons first (they sit on top of the tab rect).
    for (auto const& tab : mTabs) {
        if (tab.closeRect.width > 0.f && tab.closeRect.contains(point)) {
            if (!tab.disabled && effectiveClosable(tab)) {
                std::string const name = tab.name;
                removeTab(name);
            }
            return;
        }
    }
    if (mAddRect.width > 0.f && mAddRect.contains(point)) {
        addAutoTab();
        return;
    }
    for (auto const& tab : mTabs) {
        if (!tab.rect.contains(point)) {
            continue;
        }
        if (tab.disabled) {
            return;
        }
        std::string const name = tab.name;
        if (mOnTabClick) {
            mOnTabClick(name);
        }
        if (name != mActive && beforeLeaveAllows(name)) {
            setActiveTab(name, true);
        }
        return;
    }
}

bool Tabs::key(KeyStroke const& stroke) {
    if (stroke.ctrl) {
        return false;
    }
    switch (stroke.key) {
    case Key::Left:
    case Key::Up:
        switchRelative(-1);
        return true;
    case Key::Right:
    case Key::Down:
        switchRelative(1);
        return true;
    case Key::Home: {
        for (auto const& tab : mTabs) {
            if (!tab.disabled) {
                if (tab.name != mActive && beforeLeaveAllows(tab.name)) {
                    setActiveTab(tab.name, true);
                }
                return true;
            }
        }
        return true;
    }
    case Key::End: {
        for (auto it = mTabs.rbegin(); it != mTabs.rend(); ++it) {
            if (!it->disabled) {
                if (it->name != mActive && beforeLeaveAllows(it->name)) {
                    setActiveTab(it->name, true);
                }
                return true;
            }
        }
        return true;
    }
    default:
        return false;
    }
}

void Tabs::paintContent(Canvas& canvas, Theme const& theme) const {
    if (mTabs.empty()) {
        return;
    }
    Rgba const accent = theme.accent;
    Rgba const text   = theme.text;
    Rgba const muted  = theme.textMuted;
    Rgba const border = theme.panelBorder;
    Rgba const panel  = theme.panel;
    Rgba const button = theme.button;
    float const scale = theme.fontScale;
    float const lineH = canvas.lineHeight(scale);
    bool const  horizontal = mPosition == Position::Top || mPosition == Position::Bottom;

    // Content box for the boxed styles.
    if (mType == Type::Card) {
        Widget::paintBox(canvas, mContentBox, theme.borderRadius, panel, 1.f, 1.f);
        Widget::paintBorder(canvas, mContentBox, theme.borderRadius, border, 1.f, 1.f);
    } else if (mType == Type::BorderCard) {
        Widget::paintBox(canvas, mBounds, theme.borderRadius, panel, 1.f, 1.f);
        Widget::paintBorder(canvas, mBounds, theme.borderRadius, border, 1.f, 1.f);
        // The header strip sits inside the frame; a separator divides it from
        // the content. The frame stays visible on every side.
        canvas.fill(mHeaderRect, button, 1.f);
        if (horizontal) {
            float const sepY = mPosition == Position::Top ? mHeaderRect.bottom() - 1.f : mHeaderRect.y;
            canvas.fill({mHeaderRect.x, sepY, mHeaderRect.width, 1.f}, border, 1.f);
        } else {
            float const sepX = mPosition == Position::Left ? mHeaderRect.right() - 1.f : mHeaderRect.x;
            canvas.fill({sepX, mHeaderRect.y, 1.f, mHeaderRect.height}, border, 1.f);
        }
    } else {
        // Plain style: a separator line along the content edge of the header.
        if (mPosition == Position::Top) {
            canvas.fill({mHeaderRect.x, mHeaderRect.bottom() - 1.f, mHeaderRect.width, 1.f}, border, 1.f);
        } else if (mPosition == Position::Bottom) {
            canvas.fill({mHeaderRect.x, mHeaderRect.y, mHeaderRect.width, 1.f}, border, 1.f);
        } else if (mPosition == Position::Left) {
            canvas.fill({mHeaderRect.right() - 1.f, mHeaderRect.y, 1.f, mHeaderRect.height}, border, 1.f);
        } else {
            canvas.fill({mHeaderRect.x, mHeaderRect.y, 1.f, mHeaderRect.height}, border, 1.f);
        }
    }

    // The active pane's widget draws after the boxes and before the tab labels.
    if (Tab const* activeTab = findTab(mActive); activeTab != nullptr && activeTab->content != nullptr) {
        activeTab->content->paint(canvas, theme);
    }

    // Tabs.
    for (auto const& tab : mTabs) {
        bool const active  = tab.name == mActive;
        bool const hovered = !tab.disabled && mPointerSet && tab.rect.contains(mPointer);
        if (mType == Type::Card) {
            if (active) {
                canvas.fill(tab.rect, panel, 1.f);
                if (mPosition == Position::Top) {
                    drawRectBorder(canvas, tab.rect, border, true, true, false, true);
                    canvas.fill({tab.rect.x + 1.f, tab.rect.bottom() - 1.f, tab.rect.width - 2.f, 2.f}, panel, 1.f);
                } else if (mPosition == Position::Bottom) {
                    drawRectBorder(canvas, tab.rect, border, false, true, true, true);
                    canvas.fill({tab.rect.x + 1.f, tab.rect.y - 1.f, tab.rect.width - 2.f, 2.f}, panel, 1.f);
                } else if (mPosition == Position::Left) {
                    drawRectBorder(canvas, tab.rect, border, true, false, true, true);
                    canvas.fill({tab.rect.right() - 1.f, tab.rect.y + 1.f, 2.f, tab.rect.height - 2.f}, panel, 1.f);
                } else {
                    drawRectBorder(canvas, tab.rect, border, true, true, true, false);
                    canvas.fill({tab.rect.x - 1.f, tab.rect.y + 1.f, 2.f, tab.rect.height - 2.f}, panel, 1.f);
                }
            } else {
                Widget::paintBox(canvas, tab.rect, theme.borderRadius, button, 1.f, 1.f);
                Widget::paintBorder(canvas, tab.rect, theme.borderRadius, border, 1.f, 1.f);
            }
        } else if (mType == Type::BorderCard && active) {
            // The active cell joins the panel; extend it one unit over the
            // separator so the strip reads as connected to the content.
            if (horizontal) {
                float const y   = mPosition == Position::Top ? tab.rect.y : tab.rect.y - 1.f;
                canvas.fill({tab.rect.x, y, tab.rect.width, tab.rect.height + 1.f}, panel, 1.f);
            } else {
                float const x = mPosition == Position::Left ? tab.rect.x : tab.rect.x - 1.f;
                canvas.fill({x, tab.rect.y, tab.rect.width + 1.f, tab.rect.height}, panel, 1.f);
            }
        }

        // Label.
        Rgba ink = text;
        if (tab.disabled) {
            ink = text.withAlpha(0.4f);
        } else if (active) {
            ink = accent;
        } else if (hovered) {
            ink = accent;
        }
        float const labelW = canvas.textWidth(tab.label, scale);
        bool const  showsClose = effectiveClosable(tab) && !tab.disabled;
        float const contentW = labelW + (showsClose ? kIconGap + kCloseSize : 0.f);
        float       x         = tab.rect.x;
        if (mPosition == Position::Top || mPosition == Position::Bottom) {
            x = tab.rect.x + (tab.rect.width - contentW) * 0.5f;
        } else if (mPosition == Position::Left) {
            x = tab.rect.right() - kPadX - contentW;
        } else {
            x = tab.rect.x + kPadX;
        }
        float const textY = tab.rect.y + (tab.rect.height - lineH) * 0.5f;
        canvas.text(tab.label, {x, textY}, 0.f, ink, scale, Align::Left);
        if (showsClose) {
            bool const closeHover = mPointerSet && tab.closeRect.contains(mPointer);
            drawCloseMark(canvas, tab.closeRect, closeHover ? accent : muted);
        }
    }

    // Active indicator for the plain style.
    if (mType == Type::Default && mHasIndicator) {
        canvas.fill(mIndicator, accent, 1.f);
    }

    // Add button.
    if (mAddRect.width > 0.f) {
        bool const hot = mPointerSet && mAddRect.contains(mPointer);
        drawPlusMark(canvas, mAddRect, hot ? accent : muted);
    }
}

} // namespace bul
