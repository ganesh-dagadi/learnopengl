#include "util.hpp"

#include <array>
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

} // namespace util