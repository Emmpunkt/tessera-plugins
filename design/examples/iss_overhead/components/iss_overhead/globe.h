#pragma once
// The earth as a ball of radius 1: points on it as vectors, land or water for each of them, and the numbers every part of
// the picture shares. No LVGL in here.
#include <algorithm>
#include <cmath>
#include "earth.h"

namespace esphome::iss_overhead {

constexpr float PI = 3.14159265f, EARTH = 6371, HEIGHT = 418, ORBIT = 1 + HEIGHT / EARTH;  // kilometres; the globe is 1

struct V {
  float x = 0, y = 0, z = 0;
  V operator+(const V &o) const { return {x + o.x, y + o.y, z + o.z}; }
  V operator-(const V &o) const { return {x - o.x, y - o.y, z - o.z}; }
  V operator*(float k) const { return {x * k, y * k, z * k}; }
};
inline float dot(const V &a, const V &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V cross(const V &a, const V &b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline V unit(const V &a) { return a * (1 / std::max(1e-6f, std::sqrt(dot(a, a)))); }
// A place on the map, in degrees, and back.
inline V on_map(float lat, float lon) {
  const float a = lat * PI / 180, b = lon * PI / 180;
  return {std::cos(a) * std::cos(b), std::cos(a) * std::sin(b), std::sin(a)};
}
inline float latitude(const V &p) { return std::asin(std::clamp(p.z, -1.0f, 1.0f)) * 180 / PI; }
inline float longitude(const V &p) { return std::atan2(p.y, p.x) * 180 / PI; }
// 0 at `from`, 1 at `to`, and no corner at either end.
inline float smooth(float from, float to, float x) {
  const float t = std::clamp((x - from) / (to - from), 0.0f, 1.0f);
  return t * t * (3 - 2 * t);
}
// The same numbers at every paint, so nothing that stands still ever moves.
struct Dice {
  uint32_t seed;
  float roll() { return float((seed = seed * 1103515245u + 12345u) >> 16 & 0x7fff) / 32768.0f; }
  float bell() { return roll() + roll() + roll() - 1.5f; }
};

// Land or water, a bit for every degree, from the outlines of earth.h. Kept only while a picture is worked out.
class Atlas {
 public:
  explicit Atlas(uint8_t *bits) : bits_(bits) {
    if (!bits) return;  // no memory: water everywhere
    std::fill(bits, bits + SIZE, 0);
    for (int row = 0; row < ROWS; ++row)
      each_shore((row - 90 + 0.5f) * 10, [&](float lon) {
        // Everything east of a shore changes side; after an even number of them it is water again.
        for (int col = std::clamp(int(std::ceil(lon / 10 + 180 - 0.5f)), 0, COLS); col < COLS; ++col)
          bits_[(row * COLS + col) >> 3] ^= 1 << ((row * COLS + col) & 7);
      });
    std::fill(bits, bits + 19 * COLS / 8, 0xff);  // Antarctica
  }
  // Where the outlines of earth.h cross this latitude: shore(longitude), both in tenths of a degree.
  template <class Shore> static void each_shore(float lat, Shore shore) {
    constexpr size_t N = sizeof(earth::LAND) / sizeof(earth::LAND[0]);
    for (size_t i = 0, first = 0; i < N;) {
      if (earth::LAND[i] == earth::END) { first = ++i; continue; }
      const size_t next = earth::LAND[i + 2] == earth::END ? first : i + 2;
      const float x1 = earth::LAND[i], y1 = earth::LAND[i + 1], x2 = earth::LAND[next], y2 = earth::LAND[next + 1];
      if ((y1 > lat) != (y2 > lat)) shore(x1 + (lat - y1) * (x2 - x1) / (y2 - y1));
      i += 2;
    }
  }
  bool at(int col, int row) const {
    if (!bits_) return false;
    col = (col + 2 * COLS) % COLS, row = std::clamp(row, 0, ROWS - 1);
    const int i = row * COLS + col;
    return bits_[i >> 3] >> (i & 7) & 1;
  }
  // 0 water, 1 land, soft over the coast.
  float land(float lat, float lon) const {
    const float x = lon + 180 - 0.5f, y = lat + 90 - 0.5f, a = std::floor(x), b = std::floor(y), u = x - a, v = y - b;
    const int c = int(a), r = int(b);
    return (at(c, r) * (1 - u) + at(c + 1, r) * u) * (1 - v) + (at(c, r + 1) * (1 - u) + at(c + 1, r + 1) * u) * v;
  }
  static constexpr int COLS = 360, ROWS = 180;
  static constexpr size_t SIZE = COLS * ROWS / 8;

 private:
  uint8_t *bits_;
};

// Smooth noise, half up and half down.
inline float noise(float x, float y) {
  const int a = int(std::floor(x)), b = int(std::floor(y));
  float u = x - a, v = y - b;
  u *= u * (3 - 2 * u), v *= v * (3 - 2 * v);
  const auto at = [](int i, int j) {
    uint32_t n = uint32_t(i) * 374761393u + uint32_t(j) * 668265263u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return float((n ^ (n >> 16)) & 0xffff) / 65535.0f;
  };
  return (at(a, b) * (1 - u) + at(a + 1, b) * u) * (1 - v) + (at(a, b + 1) * (1 - u) + at(a + 1, b + 1) * u) * v - 0.5f;
}

}  // namespace esphome::iss_overhead
