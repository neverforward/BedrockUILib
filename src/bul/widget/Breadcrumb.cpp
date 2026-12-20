#include "bul/widget/Breadcrumb.h"

#include <utility>

#include "bul/widget/Button.h"
#include "bul/widget/Label.h"
#include "bul/widget/Stack.h"

namespace bul {

namespace {

/// Matches the XSmall link button: the trail text runs a little smaller than
/// body text.
constexpr float kScale = 0.8f;
/// Gap between an item, a separator and the next item.
constexpr float kGap = 4.f;

} // namespace

Breadcrumb::Breadcrumb() { applyPending(); }

Breadcrumb& Breadcrumb::item(std::string text, std::function<void()> onClick) {
    mItems.push_back(Item{std::move(text), std::move(onClick)});
    mPending = true;
    return *this;
}

Breadcrumb& Breadcrumb::separator(std::string value) {
    mSeparator = std::move(value);
    mPending   = true;
    return *this;
}

Breadcrumb& Breadcrumb::onItemClick(std::size_t index, std::function<void()> callback) {
    if (index < mItems.size()) {
        mItems[index].onClick = std::move(callback);
        mPending              = true;
    }
    return *this;
}

bool Breadcrumb::isLink(std::size_t index) const noexcept {
    return index + 1 < mItems.size() && mItems[index].onClick != nullptr;
}

bool Breadcrumb::interactive() const noexcept {
    if (mOnClick) {
        return true;
    }
    for (std::size_t i = 0; i + 1 < mItems.size(); ++i) {
        if (isLink(i)) {
            return true;
        }
    }
    return false;
}

void Breadcrumb::clear() noexcept {
    mItems.clear();
    mPending = true;
}

void Breadcrumb::applyPending() const {
    if (!mPending) {
        return;
    }
    mPending = false;
    const_cast<Breadcrumb*>(this)->rebuild();
}

void Breadcrumb::rebuild() {
    if (mItems.empty()) {
        content(nullptr);
        return;
    }

    auto row = std::make_unique<Stack>(Stack::Direction::Horizontal);
    row->gap(kGap);
    for (std::size_t i = 0; i < mItems.size(); ++i) {
        if (i > 0) {
            auto divider = std::make_unique<Label>(mSeparator, kScale);
            divider->muted(true);
            row->add(std::move(divider));
        }
        if (i + 1 == mItems.size()) {
            // The current page: muted text, never a link.
            auto current = std::make_unique<Label>(mItems[i].text, kScale);
            current->muted(true);
            row->add(std::move(current));
        } else if (mItems[i].onClick) {
            // A link button: text only, and the accent colour on hover.
            auto link = std::make_unique<Button>(mItems[i].text, [this, i] {
                if (i < mItems.size() && mItems[i].onClick) {
                    mItems[i].onClick();
                }
            });
            link->type(Button::Type::Link);
            link->size(Button::Size::XSmall);
            row->add(std::move(link));
        } else {
            row->add(std::make_unique<Label>(mItems[i].text, kScale));
        }
    }
    content(std::move(row));
}

std::vector<Widget*> Breadcrumb::children() const {
    applyPending();
    return Composite::children();
}

Size Breadcrumb::measureContent(float availableWidth, Theme const& theme, Canvas const& canvas) const {
    applyPending();
    return Composite::measureContent(availableWidth, theme, canvas);
}

void Breadcrumb::layout(Rect const& outer, Theme const& theme, Canvas const& canvas) {
    applyPending();
    Composite::layout(outer, theme, canvas);
}

void Breadcrumb::paintContent(Canvas& canvas, Theme const& theme) const {
    applyPending();
    Composite::paintContent(canvas, theme);
}

Widget* Breadcrumb::hitTest(Point point) {
    applyPending();
    return Composite::hitTest(point);
}

} // namespace bul
