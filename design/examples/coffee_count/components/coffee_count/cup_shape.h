#pragma once
// A cup of coffee seen from above, as numbers alone: how dark each point of it is, and how much milk lies on it. The foam is
// a tulip as a barista pours it, one layer for every cup of the day. Nothing here knows the screen; cup.h paints it.
//
// One unit is the cup's own radius, 0, 0 its middle, y down. The light comes from the top left.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace esphome::coffee_count::cup {

constexpr float INNER = 0.925f;   // the inside of the rim
constexpr float POOL = 0.865f;    // the coffee's surface, or the wall's foot when the cup is empty
constexpr float SAUCER = 1.37f;   // the saucer's edge
constexpr float EAR_FROM = 0.92f, EAR_TO = 1.20f, EAR = 0.115f;  // the ear: a bar on its own axis, and half its width
constexpr float EAR_X = 0.829f, EAR_Y = 0.559f;                  // that axis, at four o'clock
constexpr int MOST = 8;           // more layers than this no cup holds

inline float clamp01(float v) { return std::clamp(v, 0.0f, 1.0f); }
inline float soft(float from, float to, float v) {
  const float t = clamp01((v - from) / (to - from));
  return t * t * (3 - 2 * t);
}
inline float over(float under, float top, float share) { return under + (top - under) * share; }

// Smooth noise around 0, half up and half down.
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

// How far from the ear's edge, inside negative.
inline float ear(float x, float y) {
  const float along = std::clamp(x * EAR_X + y * EAR_Y, EAR_FROM, EAR_TO);
  const float dx = x - EAR_X * along, dy = y - EAR_Y * along;
  return std::sqrt(dx * dx + dy * dy) - EAR;
}

// How much of the dark each point takes, over cream china, over coffee where there is some, and over the bare card around it.
// `pixel` is how large one pixel is here: edges are that soft.
inline float shade(float x, float y, bool saucer, bool full, float pixel) {
  const float r = std::sqrt(x * x + y * y), e = std::max(r, 1e-4f);
  const float lit = -(x * 0.62f + y * 0.78f) / e;  // 1 where a side faces the light, -1 where it turns away
  const auto fallen = [](float d, float blur) { return 1 - soft(-blur, blur, d); };
  float dark = 0;
  const float base = saucer ? SAUCER : 1.0f, bar = ear(x, y);
  // What the thing throws on the card: a wide breath, and a dark line right under it.
  if (r > base - pixel && (saucer || bar > -pixel)) {
    const auto edge = [&](float dx, float dy) {
      const float px = x - dx, py = y - dy, round = std::sqrt(px * px + py * py) - base;
      return saucer ? round : std::min(round, ear(px, py));
    };
    dark = 0.30f * fallen(edge(0.055f, 0.085f), 0.12f) + 0.10f * fallen(edge(0.02f, 0.03f), 0.05f);
  }
  if (saucer && r > 1 - pixel && r < SAUCER + pixel) {
    // A shallow dish: its far side leans to the light, its near side away; a flat well, and a thin rolled edge.
    float dish = 0.055f - 0.05f * lit * soft(1.05f, SAUCER - 0.06f, r);
    const float roll = (r - (SAUCER - 0.035f)) / 0.035f;
    if (roll > -3) dish += 0.09f * std::exp(-(roll + 1.1f) * (roll + 1.1f) * 2.2f) + 0.10f * soft(0.0f, 1.0f, roll) * (1 - 0.8f * lit);
    const float cx = x - 0.085f, cy = y - 0.13f;
    const float thrown = std::min(std::sqrt(cx * cx + cy * cy) - 1.0f, ear(x - 0.06f, y - 0.10f));
    dish = over(dish, 0.52f, 0.62f * fallen(thrown, 0.13f));
    dark = over(dark, dish, clamp01((SAUCER - r) / pixel + 0.5f));
  }
  // The ear: a round bar, brightest on the side of the light.
  if (bar < pixel) {
    const float along = std::clamp(x * EAR_X + y * EAR_Y, EAR_FROM, EAR_TO);
    const float nx = (x - EAR_X * along) / EAR, ny = (y - EAR_Y * along) / EAR;
    const float up = std::sqrt(std::max(0.0f, 1 - nx * nx - ny * ny));
    const float glow = clamp01(0.62f * up - 0.42f * nx - 0.55f * ny + 0.28f);
    dark = over(dark, 0.03f + 0.36f * (1 - glow) + 0.22f * soft(1.10f, 0.98f, r), clamp01(0.5f - bar / pixel));
  }
  // The cup: the rolled rim, the wall inside it, and what stands in it.
  const float in = clamp01((1 - r) / pixel + 0.5f);
  if (in > 0) {
    const float lip = std::clamp((r - (1 + INNER) / 2) / ((1 - INNER) / 2), -1.0f, 1.0f);
    float china = 0.05f + 0.20f * clamp01(-lip * lit) * std::fabs(lip) + 0.05f * lip * lip;
    // The wall on the side of the light lies in its own shadow; the one across catches it.
    const float wall = 0.20f + 0.20f * lit;
    china = over(china, wall, clamp01((INNER - r) / pixel + 0.5f));
    float inside;
    const float d = r / POOL;
    if (full) {
      // The rim's shadow on the coffee, the dark line where it meets the wall, and the crema's own unevenness.
      const float cx = x - 0.07f, cy = y - 0.095f, covered = soft(POOL - 0.10f, POOL + 0.06f, std::sqrt(cx * cx + cy * cy));
      const float grain = noise(x * 9 + 40, y * 9 + 11) + 0.6f * noise(x * 21 + 7, y * 21 + 90);
      inside = 0.07f + 0.10f * grain + 0.30f * soft(0.72f, 1.0f, d) + 0.34f * covered;
    } else {
      // An empty cup is a bowl: dark under the rim towards the light, bright across from it.
      const float deep = soft(0.35f, 1.0f, d);
      inside = 0.10f + 0.17f * lit * deep + 0.06f * (1 - deep);
      const float ring = (d - 0.60f) / 0.05f;
      inside += 0.05f * std::exp(-ring * ring) * (0.6f + 0.4f * lit);
    }
    china = over(china, clamp01(inside), clamp01((POOL - r) / pixel + 0.5f));
    dark = over(dark, china, in);
  }
  return clamp01(dark);
}

// A heart round its middle, 1 to each side, its point at y = 0.8 and its lobes up to y = -1.1; about how far from its edge.
inline float heart(float x, float y, float lobes) {
  const float root = std::sqrt(std::fabs(x)), q = -1.25f * y - lobes * root, s = std::max(std::sqrt(x * x + q * q), 1e-4f);
  const float gx = (std::fabs(x) - q * lobes * 0.5f / std::max(root, 0.22f)) / s, gy = 1.25f * q / s;
  return (s - 1) / std::max(std::sqrt(gx * gx + gy * gy), 0.35f);
}

// How much milk lies on the coffee at this point: a tulip of `layers` hearts, each poured into the one under it.
// `x`, `y` in units of the surface's own radius.
inline float foam(float x, float y, int layers, float pixel) {
  // The last heart's size, the first one's, how high the last one's lobes come and how low the first one's point.
  static constexpr float POUR[MOST][4] = {{.58f, .58f, -.60f, .50f}, {.47f, .59f, -.62f, .62f}, {.41f, .61f, -.66f, .69f}, {.38f, .63f, -.70f, .74f},
                                          {.35f, .65f, -.72f, .77f}, {.33f, .66f, -.73f, .79f}, {.31f, .67f, -.74f, .80f}, {.29f, .68f, -.75f, .81f}};
  layers = std::clamp(layers, 1, MOST);
  x /= 1.1f, y /= 1.1f, pixel /= 1.1f;
  const float *p = POUR[layers - 1];
  // Poured by hand: nothing on it is quite straight.
  const float wx = x + 0.035f * noise(x * 3 + 20, y * 3 + 4) + 0.03f * y, wy = y + 0.035f * noise(x * 3 + 60, y * 3 + 33);
  const float gap = std::max(layers > 5 ? 0.028f : 0.036f, pixel * 0.9f), blur = std::max(pixel, 0.02f) * 0.5f;
  float milk = 0, open = 1;  // `open`: how much of the layers under it this one leaves to be seen
  for (int i = layers - 1; i >= 0; --i) {  // from the last one poured, on top, down to the widest
    const float up = layers > 1 ? float(i) / (layers - 1) : 0, k = over(p[1], p[0], up);
    const float tip = over(p[3], p[2] + 1.9f * p[0], up);
    const float d = heart(wx / k, (wy - tip) / k + 0.8f, over(0.62f, 0.75f, up)) * k;
    milk = std::max(milk, open * (1 - soft(-blur, blur, d)));
    open *= soft(gap - blur, gap + blur, d);  // a line of coffee shows between two layers
    if (open <= 0) break;
  }
  return milk;
}

}  // namespace esphome::coffee_count::cup
