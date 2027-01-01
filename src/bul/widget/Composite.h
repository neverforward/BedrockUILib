#pragma once

#include <memory>
#include <vector>

#include "bul/widget/Widget.h"

namespace bul {

/// A widget made of other widgets: it owns one child tree (usually a `Stack` of
/// controls and labels) and forwards measure, layout, paint and input to it.
///
/// Subclasses call `content(...)` to say what they are built from; the controls
/// inside draw themselves and handle their own events, so a composite does not
/// reimplement any of that. For example, `Breadcrumb` is a row of `Link` and
/// `Label` controls.
class BUL_API Composite : public Widget {
public:
    Composite() = default;
    explicit Composite(std::unique_ptr<Widget> content);

    /// Replaces the widget tree this control is made of; nullptr clears it.
    Composite&            content(std::unique_ptr<Widget> child);
    [[nodiscard]] Widget* content() const noexcept { return mContent.get(); }

    [[nodiscard]] std::vector<Widget*> children() const override;
    [[nodiscard]] Size                 measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void                               layout(Rect const& outer, Theme const&, Canvas const&) override;
    void                               paintContent(Canvas&, Theme const&) const override;
    [[nodiscard]] Widget*              hitTest(Point point) override;
    void                               setControlState(ControlState const& state) override;
    void                               collectFocusables(std::vector<Widget*>& out) override;
    void                               collectOverlays(std::vector<Widget*>& out) override;
    [[nodiscard]] bool                 wheel(Point point, float delta) override;
    [[nodiscard]] bool                 wheelX(Point point, float delta) override;

private:
    std::unique_ptr<Widget> mContent{};
};

} // namespace bul
