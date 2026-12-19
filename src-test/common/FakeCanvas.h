#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "bul/Canvas.h"
#include "bul/TextMetrics.h"

namespace bul::test {

/// Canvas that records what was painted and gives deterministic metrics: one
/// code point is 6 units wide and one line is 9 units high at scale 1. Code
/// points, not bytes, so a Chinese character behaves like one glyph.
class FakeCanvas final : public Canvas {
public:
    struct Fill {
        Rect  rect;
        Rgba  color;
        float alpha;
    };
    struct Stroke {
        Rect  rect;
        Rgba  color;
        float thickness;
    };
    struct Text {
        std::string value;
        Point       topLeft;
        float       boxWidth;
        float       size;
        Align       align;
        Rgba        color;
    };
    struct Image {
        Rect        rect;
        std::string source;
        Rgba        tint;
        float       alpha;
    };

    std::vector<Rect>   clips;      // the active stack
    std::vector<Rect>   clipPushes; // every push, in order
    std::vector<Fill>   fills;
    std::vector<Stroke> strokes;
    std::vector<Text>   texts;
    std::vector<Image>  images;
    /// Natural sizes the fake canvas reports for image sources; unknown ones
    /// report zero, like a canvas without image support.
    std::vector<std::pair<std::string, Size>> imageSizes;
    int                 flushes{};

    void fill(Rect const& rect, Rgba color, float alpha) override { fills.push_back({rect, color, alpha}); }

    void outline(Rect const& rect, Rgba color, float thickness) override {
        strokes.push_back({rect, color, thickness});
    }

    void text(std::string_view value, Point topLeft, float boxWidth, Rgba color, float size, Align align) override {
        texts.push_back({std::string{value}, topLeft, boxWidth, size, align, color});
    }

    [[nodiscard]] float textWidth(std::string_view value, float size) const override {
        return static_cast<float>(codePoints(value)) * 6.f * size;
    }

    [[nodiscard]] float lineHeight(float size) const override { return 9.f * size; }

    void image(Rect const& rect, std::string_view source, Rgba tint, float alpha) override {
        images.push_back({rect, std::string{source}, tint, alpha});
    }

    [[nodiscard]] Size imageSize(std::string_view source) const override {
        for (auto const& entry : imageSizes) {
            if (entry.first == source) {
                return entry.second;
            }
        }
        return {};
    }

    void pushClip(Rect const& rect) override {
        clips.push_back(rect);
        clipPushes.push_back(rect);
    }

    void popClip() override {
        if (!clips.empty()) {
            clips.pop_back();
        }
    }

    void flush() override { ++flushes; }

private:
    [[nodiscard]] static std::size_t codePoints(std::string_view value) {
        std::size_t count = 0;
        for (std::size_t i = 0; i < value.size(); i = bul::detail::nextCodePoint(value, i)) {
            ++count;
        }
        return count;
    }
};

} // namespace bul::test
