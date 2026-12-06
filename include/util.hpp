#ifndef UTIL_HPP
#define UTIL_HPP

#include <cstdint>
#include <vector>

namespace util {

inline constexpr int GLOBAL_WIDTH = 1080;
inline constexpr int GLOBAL_HEIGHT = 600;

constexpr int kColorBandsImageWidth = GLOBAL_WIDTH;
constexpr int kColorBandsImageHeight = GLOBAL_HEIGHT;
constexpr int kSmileyImageWidth = GLOBAL_WIDTH;
constexpr int kSmileyImageHeight = GLOBAL_HEIGHT;

// Returns tightly packed RGBA8 pixels, with six vertical color bands.
std::vector<std::uint8_t> generateColorBandsImage();

// Returns tightly packed RGBA8 pixels containing a smiling face.
std::vector<std::uint8_t> generateSmileyImage();

} // namespace util

#endif