#pragma once
// What the camera sees, as numbers: the air round the globe, its land, the lights of its cities and the way the station
// came. It draws nothing itself; night.h puts what it finds in masks, or in discs and lines. No LVGL in here.
#include "camera.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::iss_overhead {

// How the light of the air fades with the distance to the globe's edge, over it and on it: worked out once, asked for every pixel.
class Falloff {
 public:
  explicit Falloff(const Camera &c) : per_((SIZE - 2) / c.span()) {
    const float span = c.span(), thin = c.thin(), wide = c.wide(), deep = wide * (1.5f - c.near);
    for (int i = 0; i < SIZE - 1; ++i) {
      const float at = i / per_;
      out_[i] = 0.62f * std::exp(-at / thin) + 0.38f * haze(at, wide, span);
      in_[i] = 0.80f * std::exp(-at / (thin * 1.1f)) + (0.42f - 0.24f * c.near) * haze(at, deep, span);
    }
  }
  float over(float up) const { return out_[step(up)]; }
  float on(float down) const { return in_[step(down)]; }

 private:
  // It ends at nothing, where the picture ends.
  static float haze(float at, float wide, float span) { return std::max(0.0f, std::exp(-at / wide) - std::exp(-span / wide)); }
  int step(float at) const { return std::min(SIZE - 1, int(std::max(at, 0.0f) * per_)); }
  static constexpr int SIZE = 256;
  float out_[SIZE]{}, in_[SIZE]{}, per_;
};

struct Scene : Camera {
  // The air, the sea and the land over x0..x1, y0..y1: row(y, how much of the sky's blue each of its pixels takes).
  // What is slow (which land, how rough, how near the sun) is asked every few pixels and drawn out between them; the
  // coast is cut after that, so it stays sharp.
  template <class Row> void air(const Atlas &map, Row row) const {
    const int pw = x1 - x0, ph = y1 - y0, marks = pw / STEP + 2;
    const Falloff light(*this);
    tessera::List<Mark> above(marks), below(marks);
    tessera::List<uint8_t> line(pw);
    const auto ask = [&](int py) {
      for (int i = 0; i < marks; ++i) below[i] = mark(map, x0 + i * STEP + 0.5f, y0 + py + 0.5f);
    };
    ask(0);
    for (int py = 0; py < ph; ++py) {
      if (py % STEP == 0) std::swap(above, below), ask(py + STEP);
      const float v = (py % STEP) / float(STEP), y = y0 + py + 0.5f, bright = quiet(y);
      for (int px = 0; px < pw; ++px) {
        const float x = x0 + px + 0.5f, up = std::hypot(x - cx, y - cy) - r;
        line[px] = 0;
        if (up > span() - 1) continue;
        const float seen = card(x, y) * bright * (beside && horizon() ? smooth(words_x, words_x + (w - words_x) * 0.35f, x) : 1);
        if (seen <= 0) continue;
        const int i = px / STEP;
        const float u = (px % STEP) / float(STEP);
        const Mark m = (above[i] * (1 - u) + above[i + 1] * u) * (1 - v) + (below[i] * (1 - u) + below[i + 1] * u) * v;
        const float air = m.sun * light.over(up);
        float blue = air;
        if (up < 0.5f) {  // on the globe; its edge takes a little of both
          const float ground = 0.10f + smooth(0.36f, 0.64f, m.land) * (0.115f + m.rough);
          blue = std::min(1.0f, ground * (0.75f + 0.5f * m.sun) + m.sun * light.on(-up));
          if (up > -0.5f) blue += (air - blue) * (up + 0.5f);
        }
        line[px] = uint8_t(std::clamp(seen * blue, 0.0f, 1.0f) * 255 + 0.5f);
      }
      row(py, line.data());
    }
  }
  // Land alone, for a board that has no memory for the air: 1 where it is, soft over the coast.
  float shore(const Atlas &map, float x, float y) const {
    const float dx = (x - cx) / r, dy = (cy - y) / r;
    if (dx * dx + dy * dy > 0.985f || card(x, y) < 1) return 0;
    const V p = facing(dx, dy);
    return smooth(0.36f, 0.64f, map.land(latitude(p), longitude(p))) * quiet(y);
  }

  // The lights on the ground: put(light), the cities of earth.h with the towns around them.
  struct Light {
    Spot at;
    float size, bright;
    float x, y, z;  // its place on the globe as it is seen: 0, 0, 1 is the middle, and near the edge it is narrow towards it
  };
  template <class Put> void lights(const Atlas &map, Put put) const {
    const auto town = [&](const V &p, float size, float bright) {
      const float z = dot(p, ez);
      const Spot s = spot(p);
      if (z < 0.015f || s.x < 2 || s.y < 2 || s.x > w - 2 || s.y > h - 2) return;
      bright *= smooth(0.0f, 0.22f, z) * quiet(s.y) * (beside && horizon() ? clear(s.x, s.y) : 1);  // the air dims it near the edge
      put(Light{s, size, bright, (s.x - cx) / r, (s.y - cy) / r, z});
    };
    Dice dice{11};
    const float size = std::clamp(r * 0.0022f, 0.45f, h * 0.0045f);
    const bool small = r < h * 0.1f || r < 70;  // room for the cities alone
    for (const auto &c : earth::CITY) {
      const float lon = c[0] / 10.0f, lat = c[1] / 10.0f, much = c[2] / 9.0f, out = 0.7f + 1.7f * much;
      town(on_map(lat, lon), size * (0.75f + 0.95f * much), 0.45f + 0.55f * much);
      // More towns and further out where the city is large, and none in the sea.
      for (int i = small ? 0 : 3 + c[2] * 2; i > 0; --i) {
        const float a = lat + out * dice.bell(), b = lon + out * dice.bell() / std::max(0.4f, std::cos(lat * PI / 180));
        const float one = dice.roll(), bright = 0.12f + 0.42f * one * dice.roll();
        if (map.land(a, b) > 0.5f) town(on_map(a, b), size * 0.75f, bright);
      }
    }
  }
  // The way it goes round, back from the station in steps of so many pixels: put(where, how bright, how fresh). What it
  // just flew shines.
  template <class Put> void way_round(float step, Put put) const {
    const float turn = step / r, fades = horizon() ? w * 0.75f : r * 0.95f;
    const int n = std::min(2400, int(2 * PI / turn));
    for (int i = 1; i < n; ++i) {
      const float a = i * turn;
      const V p = (iss * std::cos(a) - way * std::sin(a)) * ring;
      if (behind(p)) continue;
      const Spot s = spot(p);
      if (s.x < 1 || s.y < 1 || s.x > w - 1 || s.y > h - 1 || card(s.x, s.y) < 1) continue;
      const float fresh = std::max(0.0f, 1 - a * r / fades);
      put(s, (0.13f + 0.87f * fresh * std::sqrt(fresh)) * clear(s.x, s.y) * quiet(s.y), fresh);
    }
  }

 private:
  static constexpr int STEP = 4;
  struct Mark {
    float land = 0, rough = 0, sun = 0;
    Mark operator*(float k) const { return {land * k, rough * k, sun * k}; }
    Mark operator+(const Mark &o) const { return {land + o.land, rough + o.rough, sun + o.sun}; }
  };
  // The point of the globe that faces the eye there, dx and dy in its radius from its middle.
  V facing(float dx, float dy) const { return ex * dx + ey * dy + ez * std::sqrt(std::max(0.0f, 1 - dx * dx - dy * dy)); }

  Mark mark(const Atlas &map, float x, float y) const {
    // The sun is just under the edge, at the right: there the air is brightest.
    const float sun_x = cx + (horizon() ? w * 0.42f : r * 0.81f), off = sun_x - cx, sun_y = cy - std::sqrt(std::max(0.0f, r * r - off * off));
    const float reach = 0.62f * std::sqrt(float(w) * h), sx = (x - sun_x) / reach, sy = (y - sun_y) / reach;
    Mark m;
    m.sun = 0.20f + 0.80f * std::exp(-(sx * sx + sy * sy));
    float dx = (x - cx) / r, dy = (cy - y) / r;
    const float d = std::sqrt(dx * dx + dy * dy);
    if ((d - 1) * r > STEP * 2) return m;
    if (d > 1) dx /= d, dy /= d;
    const V p = facing(dx, dy);
    const float lat = latitude(p), lon = longitude(p), rough = noise(lon * 0.9f, lat * 0.9f);
    m.land = map.land(lat + 0.8f * rough, lon + 0.9f * noise(lat * 1.1f + 40, lon * 1.1f));
    m.rough = 0.05f * rough;
    return m;
  }
};

}  // namespace esphome::iss_overhead
