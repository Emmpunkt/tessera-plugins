#pragma once
// The foam on a glass, as numbers: which pixels it covers and how dark each is. A few round mounds that melt into each other,
// lit from the top left. A glass that is not full yet carries a flat head of it; on a full one it stands over the rim as a
// crown, and some of it runs down the outside. No LVGL in here: mug.h puts it in its masks.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace esphome::beer_oclock {

struct Foam {
  // How far a crown stands over the rim; and what runs over the edge: where, how thick and how far. Shares of the glass:
  // of its height, and `RUN` of the foam's width.
  static constexpr float CROWN = 0.15f, RUN = 0.79f, THICK = 0.040f, DROP = 0.255f;
  struct Lump { float x, y, r; };

  // In pixels of its own picture, which is `w` by `h`.
  bool crown = false;
  float s = 0;               // the height of the glass, which everything is measured by
  int w = 0, h = 0;
  int rim = 0, foot = 0;     // the glass's rim, and where the foam ends and the beer begins
  int side = 0;              // a crown is wider than the glass is inside: by this much on either side
  Lump lumps[11];
  int count = 0;

  // Over a glass `high` high: `foot` and `rim` from the foam's own top.
  void heap(bool over_the_rim, float high, int width, int rim_at, int foot_at, int aside) {
    // Across in its own width, down and how large in the glass's height.
    static constexpr float DOME[][3] = {{.09f, .148f, .078f}, {.25f, .110f, .100f}, {.45f, .102f, .101f}, {.66f, .108f, .098f},
                                        {.85f, .140f, .084f}, {.03f, .180f, .050f}, {.97f, .180f, .050f}, {.36f, .160f, .080f},
                                        {.56f, .165f, .080f}, {.76f, .165f, .080f}, {.16f, .175f, .070f}};
    static constexpr float HEAD[][3] = {{.03f, .114f, .108f}, {.19f, .137f, .134f}, {.37f, .121f, .114f},
                                        {.55f, .142f, .142f}, {.74f, .120f, .114f}, {.93f, .136f, .132f}};
    crown = over_the_rim, s = high, w = width, rim = rim_at, foot = foot_at, side = aside;
    h = foot + int(s * (crown ? 0.27f : 0.035f));
    count = 0;
    const auto add = [&](const float (&l)[3]) {
      const float r = l[2] * s;
      lumps[count++] = {crown ? std::clamp(l[0] * w, r + 0.5f, w - r - 0.5f) : l[0] * w, l[1] * s, r};
    };
    if (crown) for (const auto &l : DOME) add(l);
    else for (const auto &l : HEAD) add(l);
  }

  // How much of this pixel is foam, 0 to 1.
  float cover(float x, float y) const {
    float in = -1e6f;  // how deep in it, in pixels
    for (int i = 0; i < count; ++i) in = std::max(in, lumps[i].r - std::hypot(x - lumps[i].x, y - lumps[i].y));
    // Under the mounds it is whole, from one wall to the other.
    const float bed = crown ? rim : std::min(s * 0.055f, foot * 0.5f), edge = crown ? std::min(x - side, w - side - x) : 1e6f;
    if (y > bed) in = std::max(in, std::min(std::min(y - bed, edge) + 1, 2.0f));
    // It ends softly, in a line that is not quite straight.
    const float wave = s * 0.007f * std::sin(x / s * 21) + s * 0.005f * std::sin(x / s * 47 + 1), soft = s * 0.012f;
    const float c = std::clamp(in + 0.5f, 0.0f, 1.0f) * std::clamp((foot + wave + soft - y) / (2 * soft), 0.0f, 1.0f);
    if (!crown) return c;
    const float thick = s * THICK, away = std::hypot(x - w * RUN, y - std::clamp(y, float(rim), drop() - thick));
    return std::max(c, std::clamp(thick - away + 0.5f, 0.0f, 1.0f));
  }

  // How much of the shade's colour it takes: the way its surface leans where the eye meets it, against the light.
  float shade(float x, float y) const {
    const float c = cover(x, y);
    if (c <= 0) return 0;
    // Every mound counts by how near it comes, so they melt together.
    const float u = 2 * x / w - 1;
    float sum = 1, nx = 0.45f * u * u * u, ny = 0.10f;
    for (int i = 0; i < count; ++i) {
      const Lump &l = lumps[i];
      const float dx = (x - l.x) / l.r, dy = (y - l.y) / l.r, q = dx * dx + dy * dy;
      if (q >= 1) continue;
      const float k = 14 * (1 - q) * (1 - q) * l.r / s * 10;
      sum += k, nx += k * dx, ny += k * dy;
    }
    nx /= sum, ny /= sum;
    // What runs down is round as a drop, and comes out of the foam without a seam.
    float own = 0;
    const float thick = s * THICK, off = x - w * RUN;
    if (crown && std::fabs(off) < thick) {
      own = std::clamp((y - rim - s * 0.03f) / (s * 0.10f), 0.0f, 1.0f);
      nx += own * (off / thick * 0.8f - nx), ny += own * (0.1f + 0.8f * std::max(0.0f, (y - (drop() - thick)) / thick) - ny);
    }
    float light = crown ? 0.84f - 0.42f * nx - 0.52f * ny - 0.22f * (nx * nx + ny * ny) : 0.88f - 0.40f * nx - 0.22f * ny - 0.18f * y / foot;
    if (s > 150) light += (crown ? 0.07f : 0.11f) * (grain(x / s * 95, y / s * 95) + grain(x / s * 45 + 9, y / s * 45));  // its bubbles
    // Where it meets the beer, the beer shines through.
    light -= 0.20f * (1 - own) * std::clamp((y - foot + s * 0.045f) / (s * 0.05f), 0.0f, 1.0f);
    return c * std::clamp((0.95f - light) * 0.62f, 0.0f, 0.6f);
  }

 private:
  float drop() const { return rim + s * DROP; }
  // Smooth noise, half up and half down.
  static float grain(float x, float y) {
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
};

}  // namespace esphome::beer_oclock
