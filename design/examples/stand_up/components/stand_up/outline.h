#pragma once
// A silhouette as one closed shape: limbs with a thickness that runs along them, melted together where they meet. What is
// worked out is the distance to its edge, so the edge is smooth at any size. No LVGL in here.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>

namespace esphome::stand_up {

// A place on a limb and half how thick it is there, in metres; x from the hip, y from the floor.
struct Knot { float x, y, r; };
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline Knot mix(const Knot &a, const Knot &b, float t) { return {mix(a.x, b.x, t), mix(a.y, b.y, t), mix(a.r, b.r, t)}; }

class Outline {
 public:
  static constexpr int KNOTS = 150, LIMBS = 16;
  struct Limb {
    int from, to;  // its knots
    float melt;    // how far it flows into what it touches
    float x1, y1, x2, y2;
  };
  // A straight limb through these knots.
  void limb(float melt, std::initializer_list<Knot> knots) {
    begin(melt);
    for (const Knot &k : knots) add(k);
  }
  // A limb that bends smoothly through them.
  void bent(float melt, std::initializer_list<Knot> through) {
    begin(melt);
    const Knot *k = through.begin();
    const int n = int(through.size());
    constexpr int PARTS = 8;
    for (int i = 0; i + 1 < n; ++i) {
      const Knot a = k[std::max(0, i - 1)], b = k[i], c = k[i + 1], d = k[std::min(n - 1, i + 2)];
      for (int p = 0; p < PARTS; ++p) add(through_four(a, b, c, d, float(p) / PARTS));
    }
    add(k[n - 1]);
  }
  void bounds(float &x1, float &y1, float &x2, float &y2) const {
    x1 = y1 = 1e6f, x2 = y2 = -1e6f;
    for (int i = 0; i < limbs_; ++i) x1 = std::min(x1, limb_[i].x1), y1 = std::min(y1, limb_[i].y1), x2 = std::max(x2, limb_[i].x2), y2 = std::max(y2, limb_[i].y2);
  }

  // How far this spot is outside the shape; less than nothing inside it.
  float distance(float x, float y) const {
    float all = 10;
    for (int i = 0; i < limbs_; ++i) {
      const Limb &l = limb_[i];
      // Too far off to matter: most limbs, for most spots.
      const float off = std::max({l.x1 - x, x - l.x2, l.y1 - y, y - l.y2});
      if (off > all + l.melt || off > FAR) continue;
      float d = 10;
      if (l.from == l.to) d = std::hypot(x - knot_[l.from].x, y - knot_[l.from].y) - knot_[l.from].r;
      for (int k = l.from; k < l.to; ++k) {
        const Knot &a = knot_[k], &b = knot_[k + 1];
        const float dx = b.x - a.x, dy = b.y - a.y, px = x - a.x, py = y - a.y;
        const float t = std::clamp((px * dx + py * dy) / std::max(1e-6f, dx * dx + dy * dy), 0.0f, 1.0f), ex = px - t * dx, ey = py - t * dy;
        d = std::min(d, std::sqrt(ex * ex + ey * ey) - mix(a.r, b.r, t));
      }
      const float near = std::max(0.0f, l.melt - std::fabs(all - d));
      all = std::min(all, d) - (l.melt > 0 ? near * near / (4 * l.melt) : 0);
    }
    return all;
  }

  // Its picture: how much of each pixel it covers. `scale` pixels to the metre, x = 0 at `ox`, the floor at `oy`. The
  // distance runs so evenly that a coarse net of it is enough; the pixels between are read off it.
  void paint(uint8_t *to, int w, int h, float scale, float ox, float oy, float *rows) const {
    const int step = step_of(scale), across = columns(w, scale);
    const auto net = [&](float *row, int j) {
      for (int i = 0; i < across; ++i) row[i] = distance((i * step + .5f - ox) / scale, (oy - j * step - .5f) / scale) * scale;
    };
    float *above = rows, *below = rows + across;
    net(below, 0);
    for (int y = 0; y < h; ++y) {
      if (y % step == 0) std::swap(above, below), net(below, y / step + 1);
      const float v = float(y % step) / step;
      for (int i = 0, x = 0; x < w; ++i) {
        const float left = mix(above[i], below[i], v), right = mix(above[i + 1], below[i + 1], v);
        for (int s = 0; s < step && x < w; ++s, ++x) *to++ = uint8_t(std::clamp(.5f - mix(left, right, float(s) / step), 0.0f, 1.0f) * 255 + .5f);
      }
    }
  }
  static int columns(int w, float scale) { return w / step_of(scale) + 2; }  // paint() wants two rows of this many

 private:
  static constexpr float FAR = 0.12f;
  static int step_of(float scale) { return scale > 260 ? 4 : scale > 130 ? 2 : 1; }
  static float curve(float a, float b, float c, float d, float t) {
    return .5f * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t * t * t);
  }
  static Knot through_four(const Knot &a, const Knot &b, const Knot &c, const Knot &d, float t) {
    return {curve(a.x, b.x, c.x, d.x, t), curve(a.y, b.y, c.y, d.y, t), curve(a.r, b.r, c.r, d.r, t)};
  }
  void begin(float melt) {
    if (limbs_ < LIMBS) ++limbs_;
    limb_[limbs_ - 1] = {knots_, knots_ - 1, melt, 1e6f, 1e6f, -1e6f, -1e6f};
  }
  void add(const Knot &k) {
    if (knots_ == KNOTS) return;
    Limb &l = limb_[limbs_ - 1];
    knot_[knots_++] = k;
    l.to = knots_ - 1;
    l.x1 = std::min(l.x1, k.x - k.r), l.y1 = std::min(l.y1, k.y - k.r), l.x2 = std::max(l.x2, k.x + k.r), l.y2 = std::max(l.y2, k.y + k.r);
  }
  Knot knot_[KNOTS]{};
  Limb limb_[LIMBS]{};
  int knots_ = 0, limbs_ = 0;
};

}  // namespace esphome::stand_up
