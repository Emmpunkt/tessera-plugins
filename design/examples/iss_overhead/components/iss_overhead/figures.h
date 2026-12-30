#pragma once
// The two small things in front of the globe, the house and the station, each in two colours. A shape is a function of u and
// v, which run from -1 to 1 over the picture with v upwards; a Figure draws it at any size and turned by any angle.
#include "camera.h"
#include "pen.h"

namespace esphome::iss_overhead {

// As it is seen from the ground through a telescope: the long beam, four pairs of wings, the cabins across.
struct Station {
  static float wings(float u, float v) {
    const float a = std::fabs(u), b = std::fabs(v);
    if (b < 0.07f || b > 0.60f) return 0;
    for (const float at : {0.86f, 0.57f})
      if (std::fabs(a - at) < 0.115f) return std::fabs(a - at) < 0.014f ? 0.35f : 1;  // two sheets on a mast
    return 0;
  }
  static float body(float u, float v) {
    if (std::fabs(v) < 0.032f && std::fabs(u) < 0.98f) return 1;     // the beam
    if (std::fabs(u) < 0.062f && v > -0.40f && v < 0.44f) return 1;  // the cabins
    if (std::fabs(v - 0.25f) < 0.052f && std::fabs(u) < 0.21f) return 1;
    if (std::fabs(std::fabs(u) - 0.27f) < 0.055f && v < -0.07f && v > -0.34f) return 0.7f;  // what sheds its warmth
    return 0;
  }
};
struct House {
  static float walls(float u, float v) {
    const bool box = std::fabs(u) < 0.62f && v < 0.12f, roof = v >= 0.02f && v < 0.98f && std::fabs(u) < 0.95f * (0.98f - v);
    const bool chimney = u > 0.34f && u < 0.56f && v > 0.2f && v < 0.80f;
    return box || roof || chimney;
  }
  static float windows(float u, float v) { return std::fabs(std::fabs(u) - 0.27f) < 0.17f && v < -0.18f && v > -0.62f; }
};

// One shape in one colour: a mask, or strips on a board that keeps its memory for the globe.
class Figure {
 public:
  // `size` across and turned by `tilt`; each pixel is looked at in sixteen places.
  void fill(float size, float tilt, float (*shape)(float, float)) {
    side_ = int(size * 1.42f) + 3;
    const float half = size / 2, mid = side_ / 2, c = std::cos(tilt), s = std::sin(tilt);
    const auto shade = [=](float x, float y) {
      float covered = 0;
      for (int i = 0; i < 16; ++i) {
        const float ax = x - 0.5f + (i % 4 + 0.5f) / 4 - mid, ay = y - 0.5f + (i / 4 + 0.5f) / 4 - mid;
        covered += shape((ax * c + ay * s) / half, (ax * s - ay * c) / half);
      }
      return covered / 16;
    };
    if (ui::pictures()) mask_.fill(side_, side_, shade);
    else strips_.fill(side_, side_, shade);
  }
  // With its middle there.
  void draw(const Pen &pen, const Spot &at, lv_color_t c) {
    const int x = int(std::lround(at.x)) - side_ / 2, y = int(std::lround(at.y)) - side_ / 2;
    mask_.draw(pen, x, y, c), strips_.draw(pen, x, y, c);
  }

 private:
  Mask mask_;
  Strips strips_;
  int side_ = 0;
};

}  // namespace esphome::iss_overhead
