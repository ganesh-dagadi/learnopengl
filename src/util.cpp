#include "util.hpp"

#include <array>
#include <cmath>
#include <cstddef>

namespace util {

std::vector<std::uint8_t> generateColorBandsImage() {
    constexpr std::array<std::array<std::uint8_t, 4>, 6> colors{{
        {{255, 0, 0, 255}},
        {{255, 255, 0, 255}},
        {{0, 255, 0, 255}},
        {{0, 255, 255, 255}},
        {{0, 0, 255, 255}},
        {{255, 0, 255, 255}},
    }};

    constexpr std::size_t width = kColorBandsImageWidth;
    constexpr std::size_t height = kColorBandsImageHeight;
    constexpr std::size_t channels = 4;
    std::vector<std::uint8_t> pixels(width * height * channels);

    for (std::size_t y = 0; y < height; ++y) {
        for (std::size_t x = 0; x < width; ++x) {
            const auto& color = colors[x * colors.size() / width];
            const std::size_t pixelOffset = (y * width + x) * channels;
            for (std::size_t channel = 0; channel < channels; ++channel) {
                pixels[pixelOffset + channel] = color[channel];
            }
        }
    }

    return pixels;
}

std::vector<std::uint8_t> generateSmileyImage() {
    constexpr std::size_t width = kSmileyImageWidth;
    constexpr std::size_t height = kSmileyImageHeight;
    constexpr std::size_t channels = 4;
    constexpr std::size_t borderWidth = 4;
    std::vector<std::uint8_t> pixels(width * height * channels);

    const float centerX = width * 0.5f;
    const float centerY = height * 0.5f;
    const float radius = std::min(width, height) * 0.38f;

    for (std::size_t y = 0; y < height; ++y) {
        for (std::size_t x = 0; x < width; ++x) {
            const std::size_t pixelOffset = (y * width + x) * channels;
            const float dx = (static_cast<float>(x) - centerX) / radius;
            const float dy = (static_cast<float>(y) - centerY) / radius;

            std::array<std::uint8_t, 4> color{{100, 180, 255, 255}};
            const float faceDistance = dx * dx + dy * dy;

            if (faceDistance <= 1.0f) {
                color = {{255, 220, 40, 255}};

                const float leftEyeDistance =
                    (dx + 0.35f) * (dx + 0.35f) + (dy + 0.25f) * (dy + 0.25f);
                const float rightEyeDistance =
                    (dx - 0.35f) * (dx - 0.35f) + (dy + 0.25f) * (dy + 0.25f);

                if (leftEyeDistance < 0.045f || rightEyeDistance < 0.045f) {
                    color = {{45, 45, 45, 255}};
                }

                const float smileCurve = 0.15f + 0.55f * dx * dx;
                const float smileDistance = std::abs(dy - smileCurve);
                if (dx >= -0.55f && dx <= 0.55f &&
                    dy >= 0.05f && smileDistance < 0.065f) {
                    color = {{80, 45, 20, 255}};
                }
            } else if (faceDistance <= 1.03f) {
                color = {{220, 150, 20, 255}};
            }

            if (x < borderWidth || x >= width - borderWidth ||
                y < borderWidth || y >= height - borderWidth) {
                color = {{0, 0, 0, 255}};
            }

            for (std::size_t channel = 0; channel < channels; ++channel) {
                pixels[pixelOffset + channel] = color[channel];
            }
        }
    }

    return pixels;
}

} // namespace util