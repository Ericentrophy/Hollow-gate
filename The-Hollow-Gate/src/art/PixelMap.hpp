#pragma once
// Pixel-art builder primitives: char-map painting plus a PixelCanvas helper for
// organic foliage clusters, beveled stone blocks, timber, and outline passes.

#include "art/Palette.hpp"
#include "core/Types.hpp"
#include <cstring>

namespace hg {

struct CharPaletteEntry {
    char ch;
    Color color;
};

template <size_t N>
inline Color lookupChar(char c, const std::array<CharPaletteEntry, N>& table) {
    if (c == '.' || c == ' ') return {0, 0, 0, 0};
    for (const auto& e : table) {
        if (e.ch == c) return e.color;
    }
    return {0, 0, 0, 0};
}

template <size_t Rows, size_t PalN>
inline void paintCharMap(Image& dst, int ox, int oy,
                         const std::array<const char*, Rows>& rows,
                         const std::array<CharPaletteEntry, PalN>& pal,
                         bool flipX = false) {
    for (int y = 0; y < int(Rows); ++y) {
        const char* row = rows[y];
        int len = int(std::strlen(row));
        for (int x = 0; x < len; ++x) {
            Color c = lookupChar(row[x], pal);
            if (c.a == 0) continue;
            int px = flipX ? (ox + len - 1 - x) : (ox + x);
            ImageDrawPixel(&dst, px, oy + y, c);
        }
    }
}

// Fast RGBA pixel canvas for pre-rendering handcrafted pixel-art sprites at startup.
struct PixelCanvas {
    int w = 0, h = 0;
    std::vector<Color> px;

    PixelCanvas() = default;
    PixelCanvas(int width, int height) : w(width), h(height), px(size_t(width * height), Color{0, 0, 0, 0}) {}

    bool inBounds(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }

    Color get(int x, int y) const {
        if (!inBounds(x, y)) return {0, 0, 0, 0};
        return px[size_t(y * w + x)];
    }

    void set(int x, int y, Color c) {
        if (!inBounds(x, y) || c.a == 0) return;
        if (c.a == 255) {
            px[size_t(y * w + x)] = c;
            return;
        }
        Color dst = px[size_t(y * w + x)];
        float a = c.a / 255.0f;
        px[size_t(y * w + x)] = {
            uint8_t(dst.r * (1.0f - a) + c.r * a),
            uint8_t(dst.g * (1.0f - a) + c.g * a),
            uint8_t(dst.b * (1.0f - a) + c.b * a),
            uint8_t(std::min(255, int(dst.a) + int(c.a)))
        };
    }

    void rect(int x0, int y0, int rw, int rh, Color c) {
        for (int y = y0; y < y0 + rh; ++y)
            for (int x = x0; x < x0 + rw; ++x)
                set(x, y, c);
    }

    void ellipse(int cx, int cy, float rx, float ry, Color c) {
        int x0 = int(std::floor(cx - rx)), x1 = int(std::ceil(cx + rx));
        int y0 = int(std::floor(cy - ry)), y1 = int(std::ceil(cy + ry));
        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) {
                float dx = (x - cx) / std::max(0.5f, rx);
                float dy = (y - cy) / std::max(0.5f, ry);
                if (dx * dx + dy * dy <= 1.0f) set(x, y, c);
            }
        }
    }

    // Painterly leaf/stone cluster with top-left sunlit rim & bottom-right core shadow
    void leafCluster(int cx, int cy, float r, Color deep, Color mid, Color hi, Color tip, uint32_t seed) {
        int ir = int(std::ceil(r)) + 1;
        for (int dy = -ir; dy <= ir; ++dy) {
            for (int dx = -ir; dx <= ir; ++dx) {
                float d = std::sqrt(float(dx * dx + dy * dy));
                uint32_t h = hash2d(cx + dx, cy + dy, seed);
                float jitter = (float(h & 31u) / 31.0f - 0.5f) * 1.6f;
                if (d > r + jitter) continue;
                float light = (-dx * 0.55f - dy * 0.75f) / std::max(1.0f, r);
                Color c = mid;
                if (light < -0.25f) c = deep;
                else if (light > 0.52f && (h % 3 != 0)) c = tip;
                else if (light > 0.12f) c = hi;
                set(cx + dx, cy + dy, c);
            }
        }
    }

    // Textured beveled stone block
    void stoneBlock(int x0, int y0, int bw, int bh, Color dk, Color md, Color hi, uint32_t seed) {
        for (int y = y0; y < y0 + bh; ++y) {
            for (int x = x0; x < x0 + bw; ++x) {
                uint32_t h = hash2d(x, y, seed);
                bool top = (y == y0);
                bool left = (x == x0);
                bool bot = (y == y0 + bh - 1);
                bool right = (x == x0 + bw - 1);
                Color c = md;
                if (top || left) c = hi;
                else if (bot || right) c = dk;
                else if (h % 9 == 0) c = dk;
                else if (h % 11 == 0) c = hi;
                set(x, y, c);
            }
        }
    }

    // Adds a crisp 1px dark hue-shifted outline around opaque pixels
    void addOutline(Color outCol = pal::outline) {
        std::vector<Color> copy = px;
        static constexpr int dx[4] = {1, -1, 0, 0};
        static constexpr int dy[4] = {0, 0, 1, -1};
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                if (copy[size_t(y * w + x)].a > 128) continue;
                bool adj = false;
                for (int k = 0; k < 4; ++k) {
                    int nx = x + dx[k], ny = y + dy[k];
                    if (nx >= 0 && ny >= 0 && nx < w && ny < h && copy[size_t(ny * w + nx)].a > 128) {
                        adj = true;
                        break;
                    }
                }
                if (adj) px[size_t(y * w + x)] = outCol;
            }
        }
    }

    Texture2D upload() const {
        Image img = GenImageColor(w, h, {0, 0, 0, 0});
        std::memcpy(img.data, px.data(), px.size() * sizeof(Color));
        Texture2D tex = LoadTextureFromImage(img);
        SetTextureFilter(tex, TEXTURE_FILTER_POINT);
        UnloadImage(img);
        return tex;
    }
};

} // namespace hg
