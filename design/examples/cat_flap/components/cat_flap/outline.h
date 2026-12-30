#pragma once
// Any shape from a few curves, as smooth in a Mask as in Strips: write its edge down as an outline once, at any size, and a
// Cover tells how much of each pixel lies inside it. Covers are numbers from 0 to 1, so shapes are put together with sums:
// std::max(a, b) is both, a * (1 - b) is a with b cut out of it, over(a, tone, b) lays b over a in a tone of its own.
// No LVGL in here.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::cat_flap {

struct Spot { float x, y; };
using Outline = tessera::List<Spot>;

// How much of a pixel an outline covers, 0 to 1, in a picture `w` wide. For a shade(x, y) that goes row by row, as those of
// Mask::fill, Mask::change and Strips::fill do: a row is worked out when its first pixel is asked for.
class Cover {
 public:
  Cover(Outline o, int w) : o_(std::move(o)), w_(w), row_(w + 2) {
    for (const Spot &s : o_) top_ = std::min(top_, s.y), foot_ = std::max(foot_, s.y);
  }
  float operator()(float x, float y) {
    if (y < top_ - 1 || y > foot_ + 1) return 0;
    if (int(y) != y_) scan(y_ = int(y));
    return std::min(1.0f, row_[int(x)]);
  }

 private:
  void scan(int y) {
    constexpr int LINES = 4;  // through a row of pixels, each covering as much of a pixel as it crosses
    const int n = int(o_.size());
    std::fill(row_.begin(), row_.end(), 0.0f);
    for (int k = 0; k < LINES; ++k) {
      const float line = y + (k + 0.5f) / LINES;
      at_.clear();
      for (int i = 0; i < n; ++i) {
        const Spot &a = o_[i], &b = o_[(i + 1) % n];
        if ((a.y <= line) == (b.y <= line)) continue;
        at_.push_back({a.x + (b.x - a.x) * (line - a.y) / (b.y - a.y), a.y < b.y ? 1 : -1});
      }
      std::sort(at_.begin(), at_.end(), [](const Cross &a, const Cross &b) { return a.x < b.x; });
      for (int i = 0, turn = 0; i + 1 < int(at_.size()); ++i) {
        turn += at_[i].turn;
        if (turn) span(at_[i].x, at_[i + 1].x, 1.0f / LINES);
      }
    }
  }
  void span(float from, float to, float weight) {
    from = std::clamp(from, 0.0f, float(w_)), to = std::clamp(to, 0.0f, float(w_));
    if (to <= from) return;
    const int a = int(from), b = int(to);
    if (a == b) return void(row_[a] += (to - from) * weight);
    row_[a] += (a + 1 - from) * weight;
    for (int x = a + 1; x < b; ++x) row_[x] += weight;
    row_[b] += (to - b) * weight;
  }
  struct Cross { float x; int turn; };
  Outline o_;
  int w_, y_ = -1;
  float top_ = 1e6f, foot_ = -1e6f;
  tessera::List<float> row_;
  tessera::List<Cross> at_;
};
inline float over(float under, float level, float cover) { return under + (level - under) * cover; }

// Where a drawing of one unit lands in the picture.
struct Fit {
  float x, y, scale;
  Spot at(Spot s) const { return {x + s.x * scale, y + s.y * scale}; }
};

struct Curve { Spot a, b, to; };  // two points it bends towards, and where it ends
template <size_t N> Outline outline(Spot from, const Curve (&curves)[N], const Fit &fit) {
  constexpr int STEPS = 16;
  Outline o;
  o.reserve(N * STEPS);
  for (const Curve &c : curves) {
    for (int i = 1; i <= STEPS; ++i) {
      const float t = float(i) / STEPS, u = 1 - t, p = u * u * u, q = 3 * u * u * t, r = 3 * u * t * t, s = t * t * t;
      o.push_back(fit.at({p * from.x + q * c.a.x + r * c.b.x + s * c.to.x, p * from.y + q * c.a.y + r * c.b.y + s * c.to.y}));
    }
    from = c.to;
  }
  return o;
}

// A line along a curve that is `thick` at its start and `thin` at its round end: a tail.
inline Outline tail(const Spot (&p)[7], float thick, float thin, const Fit &fit) {
  constexpr int STEPS = 40;
  Outline left, right;
  Spot last{}, way{};
  for (int i = 0; i <= STEPS; ++i) {
    const float all = 2.0f * i / STEPS;
    const int k = std::min(1, int(all)) * 3;
    const float t = all - k / 3, u = 1 - t;
    const auto mix = [&](float a, float b, float c, float d) { return u * u * u * a + 3 * u * u * t * b + 3 * u * t * t * c + t * t * t * d; };
    const auto lean = [&](float a, float b, float c, float d) { return u * u * (b - a) + 2 * u * t * (c - b) + t * t * (d - c); };
    last = {mix(p[k].x, p[k + 1].x, p[k + 2].x, p[k + 3].x), mix(p[k].y, p[k + 1].y, p[k + 2].y, p[k + 3].y)};
    way = {lean(p[k].x, p[k + 1].x, p[k + 2].x, p[k + 3].x), lean(p[k].y, p[k + 1].y, p[k + 2].y, p[k + 3].y)};
    const float l = std::max(1e-5f, std::sqrt(way.x * way.x + way.y * way.y)), half = (thick + (thin - thick) * i / STEPS) / 2;
    way = {way.x / l * half, way.y / l * half};
    left.push_back(fit.at({last.x + way.y, last.y - way.x}));
    right.push_back(fit.at({last.x - way.y, last.y + way.x}));
  }
  for (int i = 1; i < 12; ++i) {  // round the end
    const float a = 3.14159265f * i / 12, c = std::cos(a), s = std::sin(a);
    left.push_back(fit.at({last.x + way.y * c + way.x * s, last.y - way.x * c + way.y * s}));
  }
  left.insert(left.end(), right.rbegin(), right.rend());
  return left;
}

}  // namespace esphome::cat_flap
