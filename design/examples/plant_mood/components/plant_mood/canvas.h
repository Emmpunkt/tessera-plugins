#pragma once
// Flat shapes with smooth edges in the pixels of a Mask, one over the other and each in its own tone. So a whole plant, a
// feathered bird or a pile of stones is one picture of one ink: the tones make its depth, and both looks only change the ink.
// Only sums: no LVGL and no memory of its own.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace esphome::plant_mood {

// A shape's edge, filled row by row with how much of each pixel it covers, so every edge is smooth.
struct Outline {
  static constexpr int MOST = 98;
  float x[MOST], y[MOST];
  int n = 0;
  void add(float px, float py) {
    if (n < MOST) x[n] = px, y[n] = py, ++n;
  }
};

// Where the picture lies: `scale` pixels to the unit, x = 0 at `cx`, the rim at `cy`. `row` holds width + 2 numbers.
struct Canvas {
  uint8_t *pixels;
  int w, h;
  float scale, cx, cy;
  float *row;

  // Everything under the shape takes this tone, 0 to 1: a leaf in front hides the one behind it.
  void fill(const Outline &o, float tone) const {
    if (o.n < 3) return;
    float px[Outline::MOST], py[Outline::MOST], x1 = 1e6f, x2 = -1e6f, y1 = 1e6f, y2 = -1e6f;
    for (int i = 0; i < o.n; ++i) {
      px[i] = cx + o.x[i] * scale, py[i] = cy - o.y[i] * scale;
      x1 = std::min(x1, px[i]), x2 = std::max(x2, px[i]), y1 = std::min(y1, py[i]), y2 = std::max(y2, py[i]);
    }
    const int left = std::max(0, int(std::floor(x1))), right = std::min(w - 1, int(std::floor(x2)));
    const int top = std::max(0, int(std::floor(y1))), foot = std::min(h - 1, int(std::floor(y2)));
    if (left > right) return;
    for (int y = top; y <= foot; ++y) {
      std::fill(row + left, row + right + 2, 0.0f);
      for (int i = 0; i < o.n; ++i) {
        const int j = i + 1 < o.n ? i + 1 : 0;
        edge(px[i], py[i], px[j], py[j], float(y), left, right);
      }
      float sum = 0;
      uint8_t *p = pixels + size_t(y) * w + left;
      for (int i = left; i <= right; ++i, ++p) {
        sum += row[i];
        const float cover = std::min(1.0f, std::fabs(sum));
        if (cover > 0.004f) *p = uint8_t(*p + (tone * 255 - *p) * cover + 0.5f);
      }
    }
  }

 private:
  // The part of one edge that runs through this row, added to the pixels it passes.
  void edge(float ax, float ay, float bx, float by, float y, int left, int right) const {
    float way = 1;
    if (ay > by) std::swap(ax, bx), std::swap(ay, by), way = -1;
    if (by <= y || ay >= y + 1 || by - ay < 1e-6f) return;
    const float slope = (bx - ax) / (by - ay), from = std::max(ay, y), to = std::min(by, y + 1);
    float x0 = ax + (from - ay) * slope, x1 = ax + (to - ay) * slope;
    if (x0 > x1) std::swap(x0, x1);
    x0 = std::clamp(x0, float(left), right + 0.999f), x1 = std::clamp(x1, float(left), right + 0.999f);
    const float high = (to - from) * way;
    const int i0 = int(x0), i1 = int(x1);
    for (int i = i0; i <= i1; ++i) {
      const float a = std::max(x0, float(i)), b = std::min(x1, i + 1.0f);
      const float part = x1 - x0 < 1e-5f ? high : high * (b - a) / (x1 - x0), middle = (a + b) / 2 - i;
      row[i] += part * (1 - middle);
      row[i + 1] += part * middle;
    }
  }
};

}  // namespace esphome::plant_mood
