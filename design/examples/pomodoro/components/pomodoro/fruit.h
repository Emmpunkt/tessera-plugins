#pragma once
// The shapes, and nothing of the screen: what a tomato looks like at a point. fruit_view.h turns them into pictures.
//
//   relief   whole, on its stem, seen a little from above. x, y in half widths from the middle of the fruit; it lies
//            between -1 and 1, and between -TOP (the end of the stem) and BELLY (its foot).
//   cut      cut through the middle: five chambers, the first from twelve o'clock on. In radii from the middle.
//
// `soft` is how much of that measure one pixel is, for edges that are one pixel soft.
//
// The mathematics behind a point is heavy for a chip, so a large picture asks for it on a grid of a few pixels (`relief`,
// `cut`: light, and distances to the edges) and works each pixel out from what lies between (`tomato_from`, `slice_from`).
// A distance stays true between two points of the grid, so the edges are as sharp as when every pixel was asked for.
#include <algorithm>
#include <cmath>

namespace esphome::pomodoro {

constexpr float TOP = 1.05f, BELLY = 0.87f;
constexpr int CHAMBERS = 5;

inline float unit(float v) { return std::clamp(v, 0.0f, 1.0f); }
inline float smooth(float from, float to, float v) {
  const float t = unit((v - from) / (to - from));
  return t * t * (3 - 2 * t);
}

// How much of each of its five colours a point takes, 0 to 1, laid over each other in this order.
struct Tomato { float body = 0, lit = 0, gloss = 0, leaf = 0, leaf_lit = 0; };

namespace shape {
constexpr float LX = -0.56f, LY = -0.50f, LZ = 0.66f;    // where the light comes from: the left, over the shoulder
constexpr float LEAN_COS = 0.80f, LEAN_SIN = 0.60f;      // how far the stem leans towards whoever looks

// A point of the skin as a direction from the middle of the fruit. `rho`: 1 on the outline.
struct Skin { float x, y, z, rho; };
inline Skin skin(float x, float y) {
  // Fuller than a ball at its shoulders, with a dip where the stem goes in.
  const float dip = y < 0 ? 0.075f * std::exp(-x * x * 11) * unit(-y / BELLY) : 0;
  const float ax = std::fabs(x), v = (y - dip) / BELLY, ay = std::fabs(v);
  const float rho = std::sqrt(x * x * (0.77f + 0.23f * ax) + v * v * (0.77f + 0.23f * ay)), far = std::sqrt(x * x + v * v);
  const float k = far > 1e-4f ? std::min(rho, 1.0f) / far : 0;
  const float nx = x * k, ny = v * k;
  return {nx, ny, std::sqrt(std::max(0.0f, 1 - nx * nx - ny * ny)), rho};
}
// Five times the angle around the stem, as a cosine and a sine, turned by `turn`.
struct Five { float c, s; };
inline Five five(float u, float v, float around, float turn) {
  if (around < 1e-4f) return {1, 0};
  const float a = std::atan2(u, v) * 5 + turn * 5;
  return {std::cos(a), std::sin(a)};
}
// The green crown: how far inside a leaf the point is, in half widths; and on which side of the leaf's rib.
struct Crown { float inside, side, along; };
inline Crown crown(const Skin &p) {
  const float c = -p.y * LEAN_COS + p.z * LEAN_SIN;  // 1 where the stem stands
  if (c < 0.35f) return {-1, 0, 1};
  const float u = p.x, v = p.y * LEAN_SIN + p.z * LEAN_COS, around = std::sqrt(u * u + v * v), out = std::acos(std::min(c, 1.0f));
  const float angle = std::atan2(u, v);
  // No two leaves are the same length, and each bends a little to one side.
  const float reach = 0.86f + 0.10f * std::sin(angle * 2 + 0.7f) + 0.06f * std::cos(angle * 3);
  const float t = out / reach;
  const float bent = angle * 5 + 1.15f + 1.5f * out * std::sin(angle + 0.8f);
  const float off = std::acos(std::clamp(std::cos(bent), -1.0f, 1.0f)) / 5 * around;
  // Past its tip it stays a distance, so a grid across the tip finds the same point.
  if (t >= 1) return {reach - out - off - 0.004f, std::sin(bent), 1};
  const float half = 0.20f * std::sqrt(t + 0.03f) * (1 - t) * (1.25f - 0.25f * t) + 0.012f * (1 - t) - 0.004f;
  return {std::max(half - off, 0.15f - out), std::sin(bent), t};
}
}  // namespace shape

// What changes slowly over the skin.
struct Relief { float rim, light, back, sheen, leaf, tone; };  // `rim`, `leaf`: how far inside the outline, and inside a leaf
constexpr float FAR = -0.1f;                                    // further outside than any edge is soft

inline Relief relief(float x, float y) {
  using namespace shape;
  const Skin p = skin(x, y);
  Relief out{1 - p.rho, 0, 0, 0, FAR, 0};
  if (out.rim < FAR) return out;
  const float c = -p.y * LEAN_COS + p.z * LEAN_SIN, u = p.x, v = p.y * LEAN_SIN + p.z * LEAN_COS, around = std::sqrt(u * u + v * v);
  // Shallow folds run down from the stem and are gone below the middle.
  const float fold = smooth(-0.05f, 0.85f, c) * smooth(0.05f, 0.35f, around);
  const Five f = fold > 0 ? five(u, v, around, 0.42f) : Five{0, 0};
  const float facing = p.x * LX + p.y * LY + p.z * LZ + 0.055f * fold * f.s;
  const float crease = fold * std::max(0.0f, -f.c) * std::max(0.0f, -f.c);
  out.light = smooth(-0.42f, 0.86f, facing) * (1 - 0.20f * crease);
  // The crown throws a shadow, down and to the right.
  if (c > 0.25f) out.light *= 1 - 0.50f * smooth(-0.05f, 0.05f, crown(skin(x + LX * 0.10f, y + LY * 0.10f)).inside);
  // What the wall behind it gives back, along the dark side.
  out.back = std::max(0.0f, p.x * 0.72f + p.y * 0.62f) * smooth(0.80f, 0.98f, p.rho);
  // A window in the skin, and the sheen around it.
  const float hx = -0.40f, hy = -0.33f, hz = 0.855f, half = std::max(0.0f, p.x * hx + p.y * hy + p.z * hz);
  const float h2 = half * half, h4 = h2 * h2, h8 = h4 * h4, h16 = h8 * h8, h32 = h16 * h16;
  out.sheen = 0.30f * h16 + 0.72f * smooth(0.55f, 0.92f, h32 * h32);
  const Crown leaf = crown(p);
  out.leaf = std::max(leaf.inside, FAR);
  out.tone = 0.18f + 0.24f * leaf.side + 0.10f * leaf.along;
  return out;
}

inline Tomato tomato_from(const Relief &at, float x, float y, float soft) {
  Tomato out;
  out.body = unit(at.rim / soft * 0.92f + 0.5f);
  if (out.body > 0) {
    out.lit = out.body * unit(0.10f + 0.90f * at.light + 0.22f * at.back);
    out.gloss = out.body * unit(at.sheen);
    out.leaf = out.body * unit(at.leaf / soft + 0.5f);
    if (out.leaf > 0) out.leaf_lit = out.leaf * unit(at.tone + 0.62f * at.light * (0.75f + 0.25f * smooth(0.0f, 0.05f, at.leaf)));
  }
  // The stem, over everything: from the middle of the crown up, bending to the right.
  if (y < -0.6f) {
    const float up = unit((-0.66f - y) / 0.34f), mid = 0.10f * up * up, thick = 0.060f + 0.030f * (1 - up) * (1 - up) + 0.012f * up;
    const float stem = unit((thick - std::fabs(x - mid)) / soft + 0.5f) * unit((-0.66f - y) / soft + 0.5f) * unit((y + 1.02f - (x - mid) * 0.25f) / soft + 0.5f);
    if (stem > 0) {
      out.leaf = std::max(out.leaf, stem);
      out.leaf_lit = out.leaf_lit * (1 - stem) + stem * unit(0.62f - 0.45f * (x - mid) / thick);
    }
  }
  out.gloss *= 1 - out.leaf;
  return out;
}

// The juice in the chambers, and what is pale on it: the seeds and the wet edge.
struct Slice { float gel = 0, pale = 0; };

struct Cut { float in, seed, lit; };  // how far inside a chamber, and inside a seed; how far it faces the light

inline Cut cut(float x, float y) {
  constexpr float PART = 6.2831853f / CHAMBERS;
  const float r = std::sqrt(x * x + y * y);
  Cut out{FAR, FAR, 0};
  if (r > 0.9f || r < 0.1f) return out;
  float angle = std::atan2(x, -y);  // from twelve o'clock, clockwise
  if (angle < 0) angle += 6.2831853f;
  const int which = std::min(int(angle / PART), CHAMBERS - 1);
  const float a = angle - (which + 0.5f) * PART;  // from the chamber's own middle
  // The room inside three walls, its corners round.
  const float wall = r * std::sin(PART / 2 - std::fabs(a)) - 0.050f, rim = 0.825f - 0.02f * std::cos(a * 9) - r, core = r - 0.27f;
  const auto round = [](float p, float q, float k) {
    const float h = std::max(k - std::fabs(p - q), 0.0f) / k;
    return std::min(p, q) - h * h * k * 0.25f;
  };
  out.in = std::max(FAR, round(round(wall, rim, 0.22f), core, 0.16f));
  if (out.in < -0.04f) return out;
  // Seeds along the walls, their points to the middle.
  static const float SEED[][2] = {{0.45f, 0.02f}, {0.57f, -0.23f}, {0.59f, 0.24f}, {0.70f, 0.0f}, {0.715f, -0.36f}, {0.72f, 0.35f}};
  for (int i = 0; i < 6; ++i) {
    const float turn = 0.05f * float((which * 7 + i * 3) % 5 - 2);
    const float along = (r - SEED[i][0] - turn * 0.3f) / 0.066f, across = r * (a - SEED[i][1] - turn * 0.5f) / (0.034f * (1.15f + 0.35f * along));
    out.seed = std::max(out.seed, (1 - std::sqrt(along * along + across * across)) * 0.036f);
  }
  const float mid = (which + 0.5f) * PART, dx = x - 0.56f * std::sin(mid), dy = y + 0.56f * std::cos(mid);
  out.lit = -(dx * 0.7f + dy * 0.7f) / std::max(std::sqrt(dx * dx + dy * dy), 0.01f);
  return out;
}

inline Slice slice_from(const Cut &at, float soft) {
  Slice out;
  out.gel = unit(at.in / soft + 0.5f);
  if (out.gel <= 0) return out;
  // Wet: a thin line of light inside the upper left edge of each chamber.
  const float wet = smooth(0.005f, 0.025f, at.in) * (1 - smooth(0.03f, 0.06f, at.in)) * smooth(0.1f, 0.8f, at.lit);
  out.pale = out.gel * std::max(unit(at.seed / soft + 0.5f) * 0.92f, wet * 0.55f);
  return out;
}

// Asks `at(x, y)` on a grid of `step` pixels and gives `each(x, y, value)` for every pixel of w by h, row by row. `rows` is
// the room it works in, grid_room() values.
inline int grid_room(int w, int step) { return step > 1 ? 2 * (w / step + 2) : 0; }
template <class Value, class At, class Each> void over_grid(int w, int h, int step, Value *rows, At at, Each each) {
  if (step <= 1) {
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x) each(x, y, at(x, y));
    return;
  }
  constexpr int PARTS = sizeof(Value) / sizeof(float);
  static_assert(PARTS * sizeof(float) == sizeof(Value));
  const int across = w / step + 2;
  int held = -1;
  for (int y = 0; y < h; ++y) {
    const int row = y / step;
    if (row != held) {
      for (int k = 0; k < 2; ++k) {
        if (k == 0 && held >= 0) continue;  // the row that was the lower one
        Value *to = rows + ((row + k) & 1) * across;
        for (int i = 0; i < across; ++i) to[i] = at(i * step, (row + k) * step);
      }
      held = row;
    }
    const Value *up = rows + (row & 1) * across, *low = rows + ((row + 1) & 1) * across;
    const float down = float(y - row * step) / step;
    for (int x = 0; x < w; ++x) {
      const int i = x / step;
      const float right = float(x - i * step) / step;
      const float a = (1 - right) * (1 - down), b = right * (1 - down), c = (1 - right) * down, d = right * down;
      const float *p = reinterpret_cast<const float *>(up + i), *q = reinterpret_cast<const float *>(low + i);
      Value value;
      float *to = reinterpret_cast<float *>(&value);
      for (int n = 0; n < PARTS; ++n) to[n] = a * p[n] + b * p[n + PARTS] + c * q[n] + d * q[n + PARTS];
      each(x, y, value);
    }
  }
}

}  // namespace esphome::pomodoro
