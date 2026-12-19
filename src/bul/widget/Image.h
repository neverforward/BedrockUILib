#pragma once

#include <string>
#include <string_view>

#include "bul/widget/Widget.h"

namespace bul::spec {
struct Image;
}

namespace bul {

/// A picture drawn inside the widget's bounds.
///
/// `source` is either a resource path the UI texture loader knows, such as
/// "textures/ui/heart", or a path to a local image file ("PNG", "JPG", "BMP",
/// "TGA"); the extension tells the two apart. The picture's natural size (its
/// pixel size, drawn as GUI units) is the measured size; a style `width` /
/// `height` or `fixedSize` overrides it, and the fit mode decides how the
/// picture fills the bounds.
class BUL_API Image final : public Widget {
public:
    /// How the picture fills the bounds: keep the aspect ratio inside the box
    /// (Contain), crop to fill it (Cover), or stretch exactly to it (Stretch).
    enum class Fit { Contain, Cover, Stretch };

    explicit Image(std::string source = {}, Fit fit = Fit::Contain);

    static constexpr std::string_view kTypeName{"Image"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    Image&                           source(std::string value);
    [[nodiscard]] std::string const& source() const noexcept { return mSource; }

    Image&            fit(Fit value) noexcept;
    [[nodiscard]] Fit fit() const noexcept { return mFit; }

    /// Multiplies the picture's colours; white (the default) draws it unchanged.
    Image&             tint(Rgba value) noexcept;
    [[nodiscard]] Rgba tint() const noexcept { return mTint; }

    /// Applies a spec node; the spec layer calls this so the mapping lives here.
    Image& apply(spec::Image const& node);

    [[nodiscard]] Size measureContent(float availableWidth, Theme const&, Canvas const&) const override;
    void               paintContent(Canvas&, Theme const&) const override;

private:
    std::string mSource{};
    Fit         mFit{Fit::Contain};
    Rgba        mTint{1.f, 1.f, 1.f, 1.f};
};

} // namespace bul
