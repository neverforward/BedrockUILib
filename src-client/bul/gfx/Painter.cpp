#include "bul/gfx/Painter.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include "mc/client/game/IClientInstance.h"
#include "mc/client/gui/CaretMeasureData.h"
#include "mc/client/gui/Font.h"
#include "mc/client/gui/FontHandle.h"
#include "mc/client/gui/GuiData.h"
#include "mc/client/gui/TextMeasureData.h"
#include "mc/client/renderer/TextureGroup.h"
#include "mc/client/renderer/screen/MinecraftUIRenderContext.h"
#include "mc/deps/core/container/Blob.h"
#include "mc/deps/core/file/PathView.h"
#include "mc/deps/core/image/Image.h"
#include "mc/deps/core/math/Color.h"
#include "mc/deps/core/resource/ResourceFileSystem.h"
#include "mc/deps/core/resource/ResourceLocation.h"
#include "mc/deps/core/string/HashedString.h"
#include "mc/deps/core_graphics/ImageBuffer.h"
#include "mc/deps/input/RectangleArea.h"
#include "mc/deps/minecraft_renderer/renderer/BedrockTextureData.h"
#include "mc/deps/minecraft_renderer/renderer/IsMissingTexture.h"
#include "mc/deps/minecraft_renderer/renderer/TexturePtr.h"
#include "mc/deps/minecraft_renderer/resources/ClientTexture.h"

#include <glm/vec2.hpp>

namespace bul::gfx {

namespace {

constexpr float kLineHeight = 9.f;

[[nodiscard]] RectangleArea toArea(Rect const& rect) {
    return RectangleArea{rect.x, rect.right(), rect.y, rect.bottom()};
}

[[nodiscard]] mce::Color toMce(Rgba const& color) { return mce::Color{color.r, color.g, color.b, color.a}; }

[[nodiscard]] Rect intersect(Rect const& a, Rect const& b) {
    float const x      = std::max(a.x, b.x);
    float const y      = std::max(a.y, b.y);
    float const right  = std::min(a.right(), b.right());
    float const bottom = std::min(a.bottom(), b.bottom());
    return {x, y, std::max(right - x, 0.f), std::max(bottom - y, 0.f)};
}
/// Material the vanilla UI uses to flush solid coloured quads.
[[nodiscard]] HashedString const& fillMaterial() {
    static HashedString const material{"ui_fillColor"};
    return material;
}

[[nodiscard]] mce::Color const& white() {
    static mce::Color const color{1.f, 1.f, 1.f, 1.f};
    return color;
}

/// Material the vanilla UI uses to flush textured quads.
[[nodiscard]] HashedString const& imageMaterial() {
    static HashedString const material{"ui_textured_and_glcolor"};
    return material;
}

/// Loads one resource texture; empty when the loader answers with its missing
/// texture placeholder, which must never be drawn.
[[nodiscard]] std::shared_ptr<BedrockTextureData const>
texture(MinecraftUIRenderContext const& context, std::string_view source) {
    auto data = context.getTexture(ResourceLocation(Core::PathView(source)), false).mClientTexture;
    if (!data || data->mIsMissingTexture == IsMissingTexture::Yes) {
        return {};
    }
    return data;
}

/// A local image file is recognised by its extension; everything else is a
/// resource path for the game's texture loader.
[[nodiscard]] bool isLocalImagePath(std::string_view source) {
    auto const dot = source.find_last_of('.');
    if (dot == std::string_view::npos) {
        return false;
    }
    auto equalsIgnoreCase = [](std::string_view text, std::string_view expected) {
        if (text.size() != expected.size()) {
            return false;
        }
        for (std::size_t i = 0; i < text.size(); ++i) {
            if (std::tolower(static_cast<unsigned char>(text[i]))
                != std::tolower(static_cast<unsigned char>(expected[i]))) {
                return false;
            }
        }
        return true;
    };
    std::string_view const ext = source.substr(dot);
    return equalsIgnoreCase(ext, ".png") || equalsIgnoreCase(ext, ".jpg") || equalsIgnoreCase(ext, ".jpeg")
        || equalsIgnoreCase(ext, ".bmp") || equalsIgnoreCase(ext, ".tga");
}

/// One uploaded local image: its runtime texture location and its pixel size.
struct LocalTexture {
    ResourceLocation const* location{};
    Size                    size{};
};

/// Never destroyed: entries hold game `ResourceLocation` objects whose
/// destructors must not run while the process tears down.
[[nodiscard]] std::unordered_map<std::string, LocalTexture>& localTextures() {
    static auto* cache = new std::unordered_map<std::string, LocalTexture>();
    return *cache;
}

/// Decodes `path` with stb_image and uploads it as a runtime texture once.
/// Returns nullptr when the file cannot be read or the texture group is gone.
ResourceLocation const*
uploadLocalTexture(MinecraftUIRenderContext const& context, std::string const& path, LocalTexture& entry) {
    if (entry.location != nullptr) {
        return entry.location;
    }
    int      width    = 0;
    int      height   = 0;
    int      channels = 0;
    stbi_uc* pixels   = stbi_load(path.c_str(), &width, &height, &channels, 4);
    if (pixels == nullptr || width <= 0 || height <= 0) {
        if (pixels != nullptr) {
            stbi_image_free(pixels);
        }
        return nullptr;
    }
    auto group = context.mClient.getTextureGroup();
    if (!group) {
        stbi_image_free(pixels);
        return nullptr;
    }

    mce::Image image(
        static_cast<uint32>(width),
        static_cast<uint32>(height),
        mce::ImageFormat::RGBA8Unorm,
        mce::ImageUsage::SRGB
    );
    image.mAlphaUsage = mce::AlphaUsage::Transparent;
    image.setRawImage(
        mce::Blob(
            reinterpret_cast<std::uint8_t const*>(pixels),
            static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4
        )
    );
    stbi_image_free(pixels);

    static std::size_t nextId   = 0;
    std::string const  id       = "bedrockuilib/local/" + std::to_string(nextId++);
    auto const*        location = new ResourceLocation(Core::PathView(id), ResourceFileSystem::Raw);
    group->uploadTexture(*location, cg::ImageBuffer(std::move(image)));
    entry.location = location;
    entry.size     = {static_cast<float>(width), static_cast<float>(height)};
    return entry.location;
}

} // namespace

Painter::Painter(MinecraftUIRenderContext& context)
: mContext(context),
  mFontOwner(mContext.mClient.getFontHandle().mDefaultFont),
  mFont(*mFontOwner) {}

Painter::~Painter() { flush(); }

void Painter::fillRect(Rect const& rect, Rgba color) {
    if (rect.empty() || color.a <= 0.f) {
        return;
    }
    mContext.fillRectangle(toArea(rect), toMce(color), color.a);
    mHasFills = true;
}

void Painter::outline(Rect const& rect, Rgba color, float thickness) {
    if (rect.empty() || color.a <= 0.f || thickness <= 0.f) {
        return;
    }
    fillRect({rect.x, rect.y, rect.width, thickness}, color);
    fillRect({rect.x, rect.bottom() - thickness, rect.width, thickness}, color);
    fillRect({rect.x, rect.y + thickness, thickness, rect.height - 2.f * thickness}, color);
    fillRect({rect.right() - thickness, rect.y + thickness, thickness, rect.height - 2.f * thickness}, color);
}

void Painter::text(
    std::string_view  text,
    Point             topLeft,
    Rgba              color,
    float             scale,
    ui::TextAlignment align,
    float             width
) {
    if (text.empty() || color.a <= 0.f) {
        return;
    }
    float boxWidth = width > 0.f ? width : textWidth(text, scale) + 2.f;
    float x0       = topLeft.x;
    if (width <= 0.f && align == ui::TextAlignment::Center) {
        x0 -= boxWidth / 2.f;
    }
    if (width <= 0.f && align == ui::TextAlignment::Right) {
        x0 -= boxWidth;
    }
    RectangleArea const area{x0, x0 + boxWidth, topLeft.y, topLeft.y + lineHeight(scale) + 2.f};
    // Shadow is on for light text, matching the vanilla UI convention.
    TextMeasureData const  measure{scale, 0.f, color.r > 0.9f && color.g > 0.9f, false, false, align};
    CaretMeasureData const caret{-1, false};
    mContext.drawText(mFont, area, std::string{text}, toMce(color), color.a, align, measure, caret);
    mHasText = true;
}

void Painter::pushClip(Rect const& rect) {
    Rect const effective = mClips.empty() ? rect : intersect(mClips.back(), rect);
    mClips.push_back(effective);
    mContext.setClippingRectangle(toArea(effective));
}

void Painter::popClip() {
    if (mClips.empty()) {
        return;
    }
    mClips.pop_back();
    if (mClips.empty()) {
        mContext.setFullClippingRectangle();
    } else {
        mContext.setClippingRectangle(toArea(mClips.back()));
    }
}

void Painter::flush() {
    if (mHasFills) {
        mContext.flushImages(white(), 1.f, fillMaterial());
        mHasFills = false;
    }
    if (mHasText) {
        mContext.flushText(0.f, std::nullopt);
        mHasText = false;
    }
}

bool Painter::image(Rect const& rect, std::string_view source, Rgba tint, float alpha) {
    if (rect.empty() || source.empty() || alpha <= 0.f) {
        return false;
    }
    std::shared_ptr<BedrockTextureData const> data;
    if (isLocalImagePath(source)) {
        std::string const path     = std::string{source};
        auto&             entry    = localTextures()[path];
        auto const*       location = uploadLocalTexture(mContext, path, entry);
        if (location == nullptr) {
            return false;
        }
        data = mContext.getTexture(*location, false).mClientTexture;
        if (!data || data->mIsMissingTexture == IsMissingTexture::Yes) {
            return false;
        }
    } else {
        data = texture(mContext, source);
        if (!data) {
            return false;
        }
    }
    // The engine batches rectangles and text before images: flush what came
    // before so the picture sits above it, then flush the picture itself with
    // the tint and the fade.
    flush();
    mContext.drawImage(
        *data->mClientTexture,
        glm::vec2{rect.x, rect.y},
        glm::vec2{rect.width, rect.height},
        glm::vec2{0.f, 0.f},
        glm::vec2{1.f, 1.f},
        false
    );
    mContext.flushImages(toMce(tint), alpha, imageMaterial());
    return true;
}

Size Painter::imageSize(std::string_view source) const {
    if (isLocalImagePath(source)) {
        std::string const path  = std::string{source};
        auto&             entry = localTextures()[path];
        if (entry.size.width > 0.f && entry.size.height > 0.f) {
            return entry.size;
        }
        int width    = 0;
        int height   = 0;
        int channels = 0;
        if (stbi_info(path.c_str(), &width, &height, &channels) && width > 0 && height > 0) {
            entry.size = {static_cast<float>(width), static_cast<float>(height)};
            return entry.size;
        }
        return {};
    }
    auto data = texture(mContext, source);
    if (!data) {
        return {};
    }
    auto const width  = data->mTextureDescription->mWidth;
    auto const height = data->mTextureDescription->mHeight;
    return {static_cast<float>(width), static_cast<float>(height)};
}

Rect Painter::screen() const {
    auto gui = mContext.mClient.getGuiData();
    auto sz  = gui->mScreenSizeData->clientUIScreenSize;
    return {0.f, 0.f, sz->x, sz->y};
}

float Painter::textWidth(std::string_view text, float scale) const {
    if (text.empty()) {
        return 0.f;
    }
    // Text widths are asked for again and again every frame (measure, layout and
    // paint all reach for them), while the engine's getLineLength walks the font
    // metrics each time. Remember the answers across frames; the default font
    // and the scale are the whole key.
    auto makeKey = [scale](std::string_view value) {
        std::string key;
        key.resize(sizeof(float) + value.size());
        std::memcpy(key.data(), &scale, sizeof(float));
        if (!value.empty()) {
            std::memcpy(key.data() + sizeof(float), value.data(), value.size());
        }
        return key;
    };
    auto& cache = []() -> std::unordered_map<std::string, float>& {
        static auto* map = new std::unordered_map<std::string, float>();
        return *map;
    }();
    auto& mutex = []() -> std::mutex& {
        static std::mutex lock;
        return lock;
    }();
    std::string key = makeKey(text);
    {
        std::lock_guard guard{mutex};
        if (auto const it = cache.find(key); it != cache.end()) {
            return it->second;
        }
    }
    float const     width = static_cast<float>(mContext.getLineLength(mFont, std::string{text}, scale, false));
    std::lock_guard guard{mutex};
    if (cache.size() >= 8192u) {
        cache.clear();
    }
    cache.emplace(std::move(key), width);
    return width;
}

float Painter::lineHeight(float scale) const { return kLineHeight * scale; }

} // namespace bul::gfx
