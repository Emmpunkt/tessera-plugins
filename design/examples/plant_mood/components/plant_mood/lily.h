#pragma once
// A peace lily, worked out from how much it has had to drink. It is the plant that shows it best: a day without water and
// every leaf hangs over the side of its pot, a glass of water and it stands again within the hour.
//
// Only sums: no LVGL, no colours, no memory of its own. Units are of the plant: 1 is from the foot of the pot to the top of
// the flower of a plant that is well, x = 0 is the middle of the pot, y = 0 its rim and up is positive.
#include "canvas.h"

namespace esphome::plant_mood {

struct Bounds { float x1 = 1e6f, x2 = -1e6f, low = 1e6f, high = -1e6f; };

class Lily {
 public:
  static constexpr float POT_WIDE = 0.38f, POT_HIGH = 0.31f;

  // droop: 0 stands, 1 hangs. few: 0 the whole plant, 1 fewer leaves, 2 the few a cell can show, each broader. spread: how
  // far its leaves lean out, 1 as it grows; less in a narrow room, so it fills its height.
  // fine: a picture so large that a leaf needs more points to be round.
  Lily(float droop, int few, float spread = 1, bool fine = false) : droop_(droop), spread_(spread), few_(few), steps_(fine ? MOST : 22) {}

  // The leaves and the stems, in one ink: the leaves behind thin, the ones in front full.
  void leaves(const Canvas &c) const {
    for (const Leaf &l : LEAF)
      if (few_ <= l.few) leaf(c, l);
    for (const Bloom &b : BLOOM)
      if (few_ <= b.few) stem(c, b);
    for (const Leaf &l : FRONT)
      if (few_ <= l.few) leaf(c, l);
  }
  static constexpr int BLOOMS = 2;
  // Whether a plant this small still has flower `i`, and its white hood.
  bool has(int i) const { return few_ <= BLOOM[i].few; }
  void flower(const Canvas &c, int i) const {
    if (has(i)) hood(c, BLOOM[i]);
  }
  // The same plant without a picture, for a screen that has no memory for one: line(x1, y1, x2, y2, width, tone) for each
  // piece of a leaf or a stem, from the back to the front, and a flower's in tone 2.
  template <class Line> void strokes(Line line) const {
    const auto one = [&](const Leaf &l) {
      if (few_ > l.few) return;
      Spine s;
      blade(l, s);
      for (int i = 0; i + 2 <= steps_; i += 2) line(s.x[i], s.y[i], s.x[i + 2], s.y[i + 2], 2 * width(l, (i + 1.0f) / steps_), 0.86f * l.tone);
    };
    for (const Leaf &l : LEAF) one(l);
    for (const Bloom &b : BLOOM) {
      if (few_ > b.few) continue;
      Spine s;
      stalk(b, s);
      for (int i = 0; i + 2 <= steps_; i += 2) line(s.x[i], s.y[i], s.x[i + 2], s.y[i + 2], 0.015f, 0.72f);
    }
    for (const Leaf &l : FRONT) one(l);
    for (const Bloom &b : BLOOM) {
      if (few_ > b.few) continue;
      Outline o;
      hood_edge(b, 1, o);
      hood_edge(b, -1, o);
      const auto middle = [&](int i, float &x, float &y) { x = (o.x[i] + o.x[o.n - 1 - i]) / 2, y = (o.y[i] + o.y[o.n - 1 - i]) / 2; };
      for (int i = 4; i + 4 < o.n / 2; i += 4) {
        float x1, y1, x2, y2;
        middle(i, x1, y1), middle(i + 4, x2, y2);
        line(x1, y1, x2, y2, std::hypot(o.x[i + 2] - o.x[o.n - 3 - i], o.y[i + 2] - o.y[o.n - 3 - i]) * 0.94f, 2.0f);
      }
    }
  }
  // All of it over the rim, flowers too.
  // `every`: 1 looks at each step of a leaf; more is quicker, to try out a size.
  Bounds all(int every = 1) const {
    Bounds a = green(every);
    Bounds b;
    for (int i = 0; i < BLOOMS; ++i) {
      const Bounds f = white(i);
      reach(b, f.x1, f.low, 0), reach(b, f.x2, f.high, 0);
    }
    return {std::min(a.x1, b.x1), std::max(a.x2, b.x2), std::min(a.low, b.low), std::max(a.high, b.high)};
  }
  Bounds green(int every = 1) const {
    Bounds b;
    const auto one = [&](const Leaf &l) {
      if (few_ > l.few) return;
      Spine s;
      blade(l, s);
      for (int i = 0; i <= steps_; i += every) reach(b, s.x[i], s.y[i], width(l, float(i) / steps_));
    };
    for (const Leaf &l : LEAF) one(l);
    for (const Leaf &l : FRONT) one(l);
    for (const Bloom &f : BLOOM) {
      if (few_ > f.few) continue;
      Spine s;
      stalk(f, s);
      for (int i = 0; i <= steps_; ++i) reach(b, s.x[i], s.y[i], 0.01f);
    }
    return b;
  }
  Bounds white(int i) const {
    Bounds b;
    if (!has(i)) return {0, 0, 0, 0};
    Outline o;
    hood_edge(BLOOM[i], 1, o);
    hood_edge(BLOOM[i], -1, o);
    for (int k = 0; k < o.n; ++k) reach(b, o.x[k], o.y[k], 0.004f);
    return b;
  }
  // The yellow spike in flower `i`, from its foot to its tip.
  struct Line { float x1, y1, x2, y2; };
  Line spike(int i) const {
    const Bloom &b = BLOOM[i];
    Spine s;
    const float a = stalk(b, s), ux = std::sin(a) * size(b), uy = std::cos(a) * size(b);
    return {s.x[steps_] + ux * 0.16f, s.y[steps_] + uy * 0.16f, s.x[steps_] + ux * 0.56f, s.y[steps_] + uy * 0.56f};
  }

 private:
  static constexpr int MOST = 48;
  static constexpr float RAD = 0.0174533f;
  struct Spine { float x[MOST + 1], y[MOST + 1], a[MOST + 1]; };
  // root: where it leaves the pot; lean and bend: its first direction and how far it turns, in degrees from upright, to the
  // right; hang: the direction its tip has when the plant is dry; few: the smallest plant that still has it.
  struct Leaf { float root, lean, bend, hang, length, wide, tone; int8_t few; };
  struct Bloom { float root, lean, bend, hang, length, size; int8_t few; };

  static constexpr Leaf LEAF[] = {
      {-0.03f, -13, -22, -166, 0.66f, 0.120f, 0.40f, 1}, {0.04f, 17, 20, 164, 0.64f, 0.120f, 0.40f, 0},
      {-0.08f, -38, -56, -172, 0.60f, 0.105f, 0.46f, 0}, {0.09f, 42, 52, 170, 0.60f, 0.110f, 0.46f, 1},
      {0.00f, 3, 12, 158, 0.62f, 0.125f, 0.52f, 0},
  };
  static constexpr Leaf FRONT[] = {
      {-0.06f, -27, -46, -170, 0.62f, 0.130f, 0.78f, 2}, {0.06f, 27, 50, 172, 0.62f, 0.130f, 0.78f, 2},
      {-0.10f, -52, -58, -176, 0.50f, 0.115f, 0.90f, 2}, {0.10f, 56, 60, 177, 0.48f, 0.115f, 0.90f, 2},
      {-0.01f, -9, -26, -160, 0.47f, 0.125f, 1.00f, 2}, {0.04f, 19, 38, 163, 0.42f, 0.115f, 1.00f, 1},
  };
  static constexpr Bloom BLOOM[BLOOMS] = {
      {0.02f, 7, 6, 150, 0.50f, 0.205f, 2}, {-0.03f, -16, -12, -152, 0.42f, 0.165f, 0},
  };

  static void reach(Bounds &b, float x, float y, float r) {
    b.x1 = std::min(b.x1, x - r), b.x2 = std::max(b.x2, x + r), b.low = std::min(b.low, y - r), b.high = std::max(b.high, y + r);
  }
  float size(const Bloom &b) const { return b.size * (few_ > 1 ? 1.45f : 1); }
  static float mix(float a, float b, float t) { return a + (b - a) * t; }

  // A stem without water bends early and then hangs; one that has drunk bends slowly, over all of its length.
  void curve(float root, float lean, float bend, float hang, float length, Spine &s) const {
    float x = root, y = 0;
    const float first = lean * spread_ * (1 + 0.25f * droop_), last = mix((lean + bend) * spread_, hang, droop_), when = mix(1.5f, 0.2f + 0.62f * length, droop_);
    for (int i = 0; i <= steps_; ++i) {
      const float t = float(i) / steps_, a = (first + (last - first) * std::pow(t, when)) * RAD;
      s.x[i] = x, s.y[i] = y, s.a[i] = a;
      x += std::sin(a) * length / steps_, y += std::cos(a) * length / steps_;
    }
  }
  void blade(const Leaf &l, Spine &s) const { curve(l.root, l.lean, l.bend, l.hang, l.length, s); }
  float stalk(const Bloom &b, Spine &s) const {
    curve(b.root, b.lean, b.bend, b.hang, b.length * (few_ > 1 ? 0.8f : 1) * (spread_ > 1.1f ? 1.1f - 0.9f * (spread_ - 1.1f) : 1), s);
    return s.a[steps_];
  }
  // Half of a leaf's width at t: a stem first, then the blade, widest before its middle, to a long point.
  float width(const Leaf &l, float t) const {
    constexpr float STEM = 0.36f;
    const float stem = few_ > 1 ? 0.014f : 0.0075f;
    if (t <= STEM) return stem;
    const float u = (t - STEM) / (1 - STEM), v = std::pow(u, 0.8f);
    return stem * (1 - u) + (l.wide * (few_ > 1 ? 0.78f : 0.5f) * (1 - 0.34f * droop_) * std::pow(std::max(0.0f, std::sin(3.14159f * v)), 1.08f) * (1 - 0.12f * u));
  }
  // The strip between two distances from the spine, each a share of the width plus a bit in units.
  void strip(const Canvas &c, const Leaf &l, const Spine &s, float a, float da, float b, float db, float tone) const {
    Outline o;
    for (int i = 0; i <= steps_; ++i) side(l, s, i, a, da, o);
    for (int i = steps_; i >= 0; --i) side(l, s, i, b, db, o);
    c.fill(o, tone);
  }
  void side(const Leaf &l, const Spine &s, int i, float share, float more, Outline &o) const {
    const float half = width(l, float(i) / steps_), off = share * half + more;
    o.add(s.x[i] + std::cos(s.a[i]) * off, i ? s.y[i] - std::sin(s.a[i]) * off : 0);  // cut level with the rim
  }
  void leaf(const Canvas &c, const Leaf &l) const {
    Spine s;
    blade(l, s);
    const float px = 1 / c.scale, gap = c.scale > 60 ? std::max(px * 1.2f, 0.007f) * (1 - 0.5f * droop_) : 0;
    if (gap > 0) strip(c, l, s, -1, -gap, 1, gap, 0);        // what is behind ends a little before it
    strip(c, l, s, -1, 0, 1, 0, l.tone * 0.72f);             // the half in the light, and the stem
    strip(c, l, s, 0.0f, 0, 1, 0, l.tone);                   // the half in the shade
    if (c.scale > 90) {                                      // the rib
      Outline o;
      const float rib = std::max(px * 0.55f, 0.0028f);
      for (int i = steps_ * 36 / 100; i <= steps_; ++i) o.add(s.x[i] - std::cos(s.a[i]) * rib, s.y[i] + std::sin(s.a[i]) * rib);
      for (int i = steps_ - 1; i >= steps_ * 36 / 100; --i) o.add(s.x[i] + std::cos(s.a[i]) * rib, s.y[i] - std::sin(s.a[i]) * rib);
      c.fill(o, l.tone * 0.42f);
    }
  }
  void stem(const Canvas &c, const Bloom &b) const {
    Spine s;
    stalk(b, s);
    Outline o;
    const float half = std::max(0.0075f, 0.7f / c.scale);
    for (int i = 0; i <= steps_; ++i) o.add(s.x[i] - std::cos(s.a[i]) * half, i ? s.y[i] + std::sin(s.a[i]) * half : 0);
    for (int i = steps_; i >= 0; --i) o.add(s.x[i] + std::cos(s.a[i]) * half, i ? s.y[i] - std::sin(s.a[i]) * half : 0);
    c.fill(o, 0.72f);
  }
  // One side of a flower's hood: a leaf that stands behind its spike and ends in a point that leans over.
  void hood_edge(const Bloom &b, int way, Outline &o) const {
    Spine s;
    const float a = stalk(b, s), ux = std::sin(a), uy = std::cos(a);
    constexpr int N = 32;
    for (int k = 0; k <= N; ++k) {
      const int i = way > 0 ? k : N - k;
      const float t = float(i) / N, half = size(b) * 0.30f * (1 - 0.3f * droop_) * std::pow(std::sin(3.14159f * std::pow(t, 0.68f)), 0.9f);
      const float along = size(b) * (t - 0.04f), over = size(b) * 0.10f * t * t * (b.lean < 0 ? -1 : 1) + way * half;
      o.add(s.x[steps_] + ux * along + uy * over, s.y[steps_] + uy * along - ux * over);
    }
  }
  void hood(const Canvas &c, const Bloom &b) const {
    Outline whole;
    hood_edge(b, 1, whole);
    hood_edge(b, -1, whole);
    c.fill(whole, 1);
  }

  float droop_, spread_;
  int few_, steps_;
};

}  // namespace esphome::plant_mood
