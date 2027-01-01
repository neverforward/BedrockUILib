#include "bul/widget/Collapse.h"

#include <algorithm>
#include <utility>

#include "bul/Theme.h"
#include "bul/widget/TextFlow.h"

namespace bul {

namespace {

constexpr float kPadX        = 12.f;
constexpr float kPadY        = 6.f;
constexpr float kRowMin      = 24.f;
constexpr float kArrowW      = 7.f;
constexpr float kArrowGap    = 8.f;
constexpr float kContentPadY = 8.f;

/// A thin chevron: points right while collapsed and down while expanded.
void drawChevron(Canvas& canvas, Point center, bool down, Rgba color) {
    constexpr int kSteps = 4;
    if (down) {
        for (int i = 0; i < kSteps; ++i) {
            float const y     = center.y - 2.f + static_cast<float>(i);
            float const left  = center.x - 3.f + static_cast<float>(i);
            float const right = center.x + 3.f - static_cast<float>(i) - 1.f;
            canvas.fill({left, y, 1.f, 1.f}, color, 1.f);
            canvas.fill({right, y, 1.f, 1.f}, color, 1.f);
        }
        return;
    }
    for (int i = 0; i < kSteps; ++i) {
        float const x      = center.x - 2.f + static_cast<float>(i);
        float const top    = center.y - 3.f + static_cast<float>(i);
        float const bottom = center.y + 3.f - static_cast<float>(i) - 1.f;
        canvas.fill({x, top, 1.f, 1.f}, color, 1.f);
        canvas.fill({x, bottom, 1.f, 1.f}, color, 1.f);
    }
}

} // namespace

Collapse::Collapse() = default;

bool Collapse::containsName(std::vector<std::string> const& names, std::string const& name) const {
    return std::find(names.begin(), names.end(), name) != names.end();
}

Collapse::Entry const* Collapse::findEntry(std::string const& name) const {
    auto const it = std::find_if(mItems.begin(), mItems.end(), [&](Entry const& entry) { return entry.name == name; });
    return it == mItems.end() ? nullptr : &*it;
}

Collapse::Entry* Collapse::findEntry(std::string const& name) {
    auto const it = std::find_if(mItems.begin(), mItems.end(), [&](Entry const& entry) { return entry.name == name; });
    return it == mItems.end() ? nullptr : &*it;
}

bool Collapse::anyEnabled() const noexcept {
    return std::any_of(mItems.begin(), mItems.end(), [](Entry const& entry) { return !entry.disabled; });
}

int Collapse::firstEnabled() const noexcept {
    for (std::size_t i = 0; i < mItems.size(); ++i) {
        if (!mItems[i].disabled) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

Collapse& Collapse::accordion(bool value) noexcept {
    if (mAccordion != value) {
        mAccordion = value;
        normalizeActive();
    }
    return *this;
}

Collapse& Collapse::expandIconPosition(IconPosition value) noexcept {
    mIconPosition = value;
    return *this;
}

void Collapse::normalizeActive() {
    std::vector<std::string> cleaned;
    cleaned.reserve(mActive.size());
    for (auto const& name : mActive) {
        if (!containsName(cleaned, name)) {
            cleaned.push_back(name);
        }
    }
    if (mAccordion && cleaned.size() > 1) {
        cleaned.resize(1);
    }
    mActive = std::move(cleaned);
    updateParents();
}

Collapse& Collapse::activeNames(std::vector<std::string> names) {
    mActive = std::move(names);
    normalizeActive();
    return *this;
}

Collapse& Collapse::setActiveNames(std::vector<std::string> names) { return activeNames(std::move(names)); }

Collapse& Collapse::beforeCollapse(BeforeCollapse callback) {
    mBeforeCollapse = std::move(callback);
    return *this;
}

Collapse& Collapse::onChange(ChangeEvent callback) {
    mOnChange = std::move(callback);
    return *this;
}

void Collapse::updateParents() {
    for (auto& entry : mItems) {
        if (entry.content != nullptr) {
            entry.content->setParent(containsName(mActive, entry.name) ? this : nullptr);
        }
    }
}

Collapse& Collapse::item(Item source) {
    if (source.name.empty() || findEntry(source.name) != nullptr) {
        return *this;
    }
    Entry entry;
    entry.name     = std::move(source.name);
    entry.title    = std::move(source.title);
    entry.content  = std::move(source.content);
    entry.icon     = std::move(source.icon);
    entry.disabled = source.disabled;
    mItems.push_back(std::move(entry));
    updateParents();
    return *this;
}

Collapse& Collapse::item(std::string name, std::string title, std::unique_ptr<Widget> content, bool disabled) {
    Item source;
    source.name     = std::move(name);
    source.title    = std::move(title);
    source.content  = std::move(content);
    source.disabled = disabled;
    return item(std::move(source));
}

Collapse& Collapse::title(std::string const& name, std::string title) {
    if (Entry* entry = findEntry(name); entry != nullptr) {
        entry->title = std::move(title);
    }
    return *this;
}

Collapse& Collapse::content(std::string const& name, std::unique_ptr<Widget> content) {
    if (Entry* entry = findEntry(name); entry != nullptr) {
        entry->content = std::move(content);
        updateParents();
    }
    return *this;
}

Collapse& Collapse::icon(std::string const& name, std::string icon) {
    if (Entry* entry = findEntry(name); entry != nullptr) {
        entry->icon = std::move(icon);
    }
    return *this;
}

Collapse& Collapse::disabled(std::string const& name, bool value) {
    if (Entry* entry = findEntry(name); entry != nullptr) {
        entry->disabled = value;
        if (value && mFocused && mFocusIndex >= 0 && static_cast<std::size_t>(mFocusIndex) < mItems.size() &&
            &mItems[static_cast<std::size_t>(mFocusIndex)] == entry) {
            mFocusIndex = firstEnabled();
        }
    }
    return *this;
}

Collapse& Collapse::remove(std::string const& name) {
    auto const it = std::find_if(mItems.begin(), mItems.end(), [&](Entry const& entry) { return entry.name == name; });
    if (it == mItems.end()) {
        return *this;
    }
    if (it->content != nullptr) {
        it->content->setParent(nullptr);
    }
    mItems.erase(it);
    mActive.erase(std::remove(mActive.begin(), mActive.end(), name), mActive.end());
    if (mFocused) {
        mFocusIndex = firstEnabled();
    }
    return *this;
}

bool Collapse::isActive(std::string const& name) const {
    return findEntry(name) != nullptr && containsName(mActive, name);
}

void Collapse::toggleAt(std::size_t index) {
    if (index >= mItems.size()) {
        return;
    }
    Entry const& entry = mItems[index];
    if (entry.disabled) {
        return;
    }
    bool const active = containsName(mActive, entry.name);
    std::vector<std::string> next = mActive;
    if (mAccordion) {
        next.clear();
        if (!active) {
            next.push_back(entry.name);
        }
    } else if (active) {
        next.erase(std::remove(next.begin(), next.end(), entry.name), next.end());
    } else {
        next.push_back(entry.name);
    }
    if (next == mActive) {
        return;
    }
    if (mBeforeCollapse && !mBeforeCollapse(next, mActive)) {
        return;
    }
    mActive = std::move(next);
    updateParents();
    if (mOnChange) {
        mOnChange(mActive);
    }
}

float Collapse::headerHeight(Theme const& theme, Canvas const& canvas) const {
    return std::max(kRowMin, canvas.lineHeight(theme.fontScale) + 2.f * kPadY);
}

float Collapse::iconSlotWidth(Entry const& entry, Theme const& theme, Canvas const& canvas) const {
    if (entry.icon.empty()) {
        return kArrowW;
    }
    return std::max(kArrowW, canvas.textWidth(entry.icon, theme.fontScale));
}

Size Collapse::measureContent(float availableWidth, Theme const& theme, Canvas const& canvas) const {
    if (mItems.empty()) {
        return {mMargin.horizontal(), mMargin.vertical()};
    }
    float const scale      = theme.fontScale;
    float const rowH       = headerHeight(theme, canvas);
    float const innerAvail = availableWidth > 0.f ? std::max(availableWidth - 2.f * kPadX, 0.f) : 0.f;
    float       width      = 0.f;
    float       height     = 0.f;
    for (auto const& entry : mItems) {
        float const slotW  = iconSlotWidth(entry, theme, canvas);
        float const titleW = canvas.textWidth(entry.title, scale);
        width              = std::max(width, 2.f * kPadX + slotW + kArrowGap + titleW);
        height += rowH;
        if (containsName(mActive, entry.name) && entry.content != nullptr) {
            Size const contentSize = entry.content->measure(innerAvail, theme, canvas);
            width                  = std::max(width, contentSize.width + 2.f * kPadX);
            height += contentSize.height + kContentPadY;
        }
    }
    if (availableWidth > 0.f) {
        width = std::min(width, availableWidth);
    }
    return {width + mMargin.horizontal(), height + mMargin.vertical()};
}

void Collapse::buildGeometry(Theme const& theme, Canvas const& canvas) {
    for (auto& entry : mItems) {
        entry.headerRect  = {};
        entry.contentRect = {};
        entry.itemRect    = {};
    }
    if (mItems.empty()) {
        return;
    }
    float const rowH   = headerHeight(theme, canvas);
    float const x      = mBounds.x;
    float const width  = mBounds.width;
    float const innerW = std::max(width - 2.f * kPadX, 0.f);
    float       y      = mBounds.y;
    for (auto& entry : mItems) {
        float const top   = y;
        entry.headerRect  = {x, top, width, rowH};
        y += rowH;
        if (containsName(mActive, entry.name) && entry.content != nullptr) {
            Size const contentSize = entry.content->measure(innerW, theme, canvas);
            entry.contentRect      = {x + kPadX, y, innerW, contentSize.height};
            y += contentSize.height + kContentPadY;
        }
        entry.itemRect = {x, top, width, y - top};
    }
}

void Collapse::layout(Rect const& outer, Theme const& theme, Canvas const& canvas) {
    Widget::layout(outer, theme, canvas);
    buildGeometry(theme, canvas);
    for (auto& entry : mItems) {
        if (containsName(mActive, entry.name) && entry.content != nullptr) {
            entry.content->layout(entry.contentRect, theme, canvas);
        }
    }
}

void Collapse::setPointer(Point point) {
    mPointer    = point;
    mPointerSet = true;
}

void Collapse::setHovered(bool hovered) {
    // The host stops sending pointer moves as soon as the pointer leaves the
    // Collapse for a non-interactive child (a Label in an expanded body), so
    // hover must drop the stored header pointer instead of keeping the old one.
    if (!hovered) {
        mPointerSet = false;
    }
}

void Collapse::setFocused(bool focused) {
    mFocused = focused;
    if (focused) {
        if (mFocusIndex < 0 || static_cast<std::size_t>(mFocusIndex) >= mItems.size() ||
            mItems[static_cast<std::size_t>(mFocusIndex)].disabled) {
            mFocusIndex = firstEnabled();
        }
    } else {
        mFocusIndex   = -1;
        mFocusVisible = false;
    }
}

bool Collapse::focusable() const noexcept { return anyEnabled(); }

void Collapse::activateAt(Point point) {
    if (!displayed() || !mBounds.contains(point)) {
        return;
    }
    for (std::size_t i = 0; i < mItems.size(); ++i) {
        if (mItems[i].headerRect.contains(point)) {
            if (!mItems[i].disabled) {
                mFocusIndex   = static_cast<int>(i);
                mFocusVisible = false; // pointer interaction: no persisted focus highlight
            }
            toggleAt(i);
            return;
        }
    }
}

bool Collapse::key(KeyStroke const& stroke) {
    if (stroke.ctrl || mItems.empty()) {
        return false;
    }
    int const count = static_cast<int>(mItems.size());
    switch (stroke.key) {
    case Key::Up:
    case Key::Down: {
        int const direction = stroke.key == Key::Down ? 1 : -1;
        int       current   = mFocusIndex;
        for (int step = 0; step < count; ++step) {
            if (current < 0) {
                current = direction > 0 ? -1 : count;
            }
            current = ((current + direction) % count + count) % count;
            if (!mItems[static_cast<std::size_t>(current)].disabled) {
                mFocusIndex = current;
                mFocusVisible = true;
                return true;
            }
        }
        return true;
    }
    case Key::Home:
    case Key::End: {
        if (stroke.key == Key::Home) {
            int const index = firstEnabled();
            if (index >= 0) {
                mFocusIndex = index;
                mFocusVisible = true;
            }
        } else {
            for (int i = count - 1; i >= 0; --i) {
                if (!mItems[static_cast<std::size_t>(i)].disabled) {
                    mFocusIndex = i;
                    mFocusVisible = true;
                    break;
                }
            }
        }
        return true;
    }
    case Key::Enter:
    case Key::Space:
        if (mFocusIndex >= 0 && static_cast<std::size_t>(mFocusIndex) < mItems.size() &&
            !mItems[static_cast<std::size_t>(mFocusIndex)].disabled) {
            mFocusVisible = true;
            toggleAt(static_cast<std::size_t>(mFocusIndex));
            return true;
        }
        return false;
    default:
        return false;
    }
}

void Collapse::setControlState(ControlState const& state) {
    mState = state;
    for (auto& entry : mItems) {
        if (containsName(mActive, entry.name) && entry.content != nullptr) {
            entry.content->setControlState(state);
        }
    }
}

Widget* Collapse::hitTest(Point point) {
    if (!displayed() || !mBounds.contains(point)) {
        return nullptr;
    }
    for (auto& entry : mItems) {
        if (containsName(mActive, entry.name) && entry.content != nullptr && entry.contentRect.contains(point)) {
            if (Widget* hit = entry.content->hitTest(point)) {
                return hit;
            }
        }
    }
    return this;
}

std::vector<Widget*> Collapse::children() const {
    std::vector<Widget*> out;
    for (auto const& entry : mItems) {
        if (containsName(mActive, entry.name) && entry.content != nullptr) {
            out.push_back(entry.content.get());
        }
    }
    return out;
}

void Collapse::collectFocusables(std::vector<Widget*>& out) {
    if (!displayed()) {
        return;
    }
    if (focusable() && interactive()) {
        out.push_back(this);
    }
    for (auto& entry : mItems) {
        if (containsName(mActive, entry.name) && entry.content != nullptr) {
            entry.content->collectFocusables(out);
        }
    }
}

void Collapse::collectOverlays(std::vector<Widget*>& out) {
    for (auto& entry : mItems) {
        if (containsName(mActive, entry.name) && entry.content != nullptr) {
            entry.content->collectOverlays(out);
        }
    }
}

bool Collapse::wheel(Point point, float delta) {
    if (!displayed() || !mBounds.contains(point)) {
        return false;
    }
    for (auto& entry : mItems) {
        if (containsName(mActive, entry.name) && entry.content != nullptr && entry.contentRect.contains(point)) {
            if (entry.content->wheel(point, delta)) {
                return true;
            }
        }
    }
    return false;
}

bool Collapse::wheelX(Point point, float delta) {
    if (!displayed() || !mBounds.contains(point)) {
        return false;
    }
    for (auto& entry : mItems) {
        if (containsName(mActive, entry.name) && entry.content != nullptr && entry.contentRect.contains(point)) {
            if (entry.content->wheelX(point, delta)) {
                return true;
            }
        }
    }
    return false;
}

void Collapse::paintContent(Canvas& canvas, Theme const& theme) const {
    if (mItems.empty()) {
        return;
    }
    Rgba const accent  = theme.accent;
    Rgba const border  = theme.panelBorder;
    Rgba const muted   = theme.textMuted;
    Rgba const baseInk = theme.text;
    float const scale  = theme.fontScale;
    float const lineH  = canvas.lineHeight(scale);

    Rgba const surface = theme.background.value_or(theme.panel);
    Widget::paintBox(canvas, mBounds, theme.borderRadius, surface, 1.f, theme.borderWidth.value_or(0.f));
    if (theme.border) {
        Widget::paintBorder(canvas, mBounds, theme.borderRadius, *theme.border, theme.borderWidth.value_or(1.f), 1.f);
    }

    // Expanded panes draw above the surface and below the headers.
    for (auto const& entry : mItems) {
        if (containsName(mActive, entry.name) && entry.content != nullptr) {
            entry.content->paint(canvas, theme);
        }
    }

    // A separator line closes every item.
    for (auto const& entry : mItems) {
        if (entry.itemRect.height > 0.f) {
            canvas.fill({entry.itemRect.x, entry.itemRect.bottom() - 1.f, entry.itemRect.width, 1.f}, border, 1.f);
        }
    }

    for (std::size_t i = 0; i < mItems.size(); ++i) {
        auto const& entry     = mItems[i];
        bool const  expanded  = containsName(mActive, entry.name);
        bool const  hovered   = !entry.disabled && mPointerSet && entry.headerRect.contains(mPointer);
        bool const  focused   = mFocused && mFocusVisible && static_cast<int>(i) == mFocusIndex;
        if (!entry.disabled && (hovered || focused)) {
            canvas.fill(entry.headerRect, theme.button, 1.f);
        }

        Rgba const ink       = entry.disabled ? baseInk.withAlpha(0.4f) : (hovered || focused ? accent : baseInk);
        float const  slotW   = iconSlotWidth(entry, theme, canvas);
        float const  slotX   = mIconPosition == IconPosition::Left ? entry.headerRect.x + kPadX
                                                                   : entry.headerRect.right() - kPadX - slotW;
        float const  titleX  = mIconPosition == IconPosition::Left ? slotX + slotW + kArrowGap : entry.headerRect.x + kPadX;
        float const  titleW  = std::max(entry.headerRect.width - 2.f * kPadX - slotW - kArrowGap, 0.f);
        float const  textY   = entry.headerRect.y + (entry.headerRect.height - lineH) / 2.f;
        detail::drawFittedText(canvas, entry.title, {titleX, textY}, titleW, scale, ink);

        Rgba const iconInk = entry.disabled ? muted.withAlpha(0.4f) : (hovered || focused ? accent : muted);
        if (!entry.icon.empty()) {
            float const iconW = canvas.textWidth(entry.icon, scale);
            canvas.text(
                entry.icon,
                {slotX + (slotW - iconW) / 2.f, entry.headerRect.y + (entry.headerRect.height - lineH) / 2.f},
                0.f,
                iconInk,
                scale,
                Align::Left
            );
        } else {
            drawChevron(
                canvas,
                {slotX + slotW * 0.5f, entry.headerRect.y + entry.headerRect.height * 0.5f},
                expanded,
                iconInk
            );
        }
    }
}

} // namespace bul
