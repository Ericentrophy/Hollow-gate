#pragma once
// Captures the 480x270 virtual render texture to PNG at 3x nearest-neighbor (1440x810).
// Never captures OS desktop pixels; reads directly from the game's render target.

#include "core/Types.hpp"
#include <ctime>
#include <filesystem>

namespace hg {

inline bool saveCanvasPng(const RenderTexture2D& canvas, const std::string& name, int scaleMul = 3) {
    std::error_code ec;
    std::filesystem::create_directories("captures", ec);

    Image img = LoadImageFromTexture(canvas.texture);
    if (!img.data) return false;
    ImageFlipVertical(&img);
    if (scaleMul > 1) {
        ImageResizeNN(&img, W * scaleMul, H * scaleMul);
    }
    std::string path = "captures/" + name + ".png";
    bool ok = ExportImage(img, path.c_str());
    UnloadImage(img);
    return ok;
}

inline std::string timestampShotName() {
    std::time_t now = std::time(nullptr);
    std::tm tmv{};
    localtime_s(&tmv, &now);
    char buf[64];
    std::strftime(buf, sizeof(buf), "shot_%Y%m%d_%H%M%S", &tmv);
    return std::string(buf);
}

} // namespace hg
