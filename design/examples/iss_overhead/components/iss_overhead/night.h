#pragma once
// The night over the whole card, painted: the stars, the globe in its air with its cities lit, the way the station came, and
// the house and the station in front of it.
//
// The globe is one mask of the sky's blue and its lights another of a warm white: two colours, laid over each other. A board
// without PSRAM has room for the first alone; its lights are points and the station's way is strips. And where other tiles
// have taken that memory too, the globe is a dark disc under rings of air, each fainter.
#include <memory>
#include "figures.h"
#include "scene.h"

namespace esphome::iss_overhead {

struct Box { int x = 0, y = 0, w = 0, h = 0; };

class Night : public Drawing {
 public:
  Scene scene;
  tessera::List<Box> words;  // where no star shines through the letters
  Box plough;                // where the Plough hangs, empty for none

  // Gives the memory of the picture back, for the words that are laid before it.
  void drop() { air_.drop(), lights_.drop(); }

  // Works the picture out: once when the tile is made, and again when the station has moved so far that it shows.
  // `spare` is the memory the large words beside it need on a board that has little.
  void rise(int spare) {
    drop();
    const bool rich = ui::pictures();
    scene.room = rich ? 0 : Mask::most() - spare;
    scene.look();
    {
      const std::unique_ptr<uint8_t, void (*)(void *)> bits(static_cast<uint8_t *>(roomy::allocate(Atlas::SIZE)), roomy::release);
      const Atlas map(bits.get());
      globe(map);
      sparks_.clear();
      if (rich) glow(map);
      else sparks(map), trail();
    }
    stars();
    const float tilt = scene.house_tilt, up = scene.house * 0.44f;  // its feet a little in the ground
    house_ = {scene.house_at.x + std::sin(tilt) * up, scene.house_at.y - std::cos(tilt) * up};
    walls_.fill(scene.house, tilt, House::walls);
    windows_.fill(scene.house, tilt, House::windows);
    wings_.fill(scene.station, scene.iss_tilt, Station::wings);
    body_.fill(scene.station, scene.iss_tilt, Station::body);
    again();
  }

 protected:
  void paint(const Pen &pen) override {
    const lv_color_t ink = ui::color(theme::INSTRUMENT_INK), sky = lv_color_mix(ui::hue(Hue::BLUE), ink, 184), warm = lv_color_mix(ui::hue(Hue::YELLOW), ink, 205);
    const lv_color_t tint[] = {ink, lv_color_mix(ui::hue(Hue::ORANGE), ink, 90), lv_color_mix(ui::hue(Hue::BLUE), ink, 110)};
    for (const Star &s : stars_) pen.disc(s.x, s.y, s.size, tint[s.tint], s.opa);
    if (air_.made()) air_.draw(pen, scene.x0, scene.y0, sky);
    else plain(pen, sky);
    lights_.draw(pen, 0, 0, warm);
    for (const Star &s : sparks_) pen.disc(s.x, s.y, s.size, warm, s.opa);
    trail_.draw(pen, trail_x_, trail_y_, warm);
    walls_.draw(pen, house_, ink);
    windows_.draw(pen, house_, ui::hue(Hue::ORANGE));
    wings_.draw(pen, scene.iss_at, warm);
    body_.draw(pen, scene.iss_at, ink);
  }

 private:
  struct Star { int16_t x, y; uint8_t size, opa, tint; };

  // The air and the ground in their mask, or the land alone.
  void globe(const Atlas &map) {
    const int w = scene.x1 - scene.x0, h = scene.y1 - scene.y0;
    if (uint8_t *to = air_.open(w, h)) {
      scene.air(map, [to, w](int y, const uint8_t *row) { std::copy(row, row + w, to + size_t(y) * w); });
      land_.fill(0, 0, [](float, float) { return 0.0f; });
    } else {
      land_.fill(w, h, [&](float x, float y) { return scene.shore(map, scene.x0 + x, scene.y0 + y); });
    }
  }
  // The globe without its mask.
  void plain(const Pen &pen, lv_color_t sky) {
    static constexpr uint8_t AIR[] = {14, 30, 52, 92, 170, 214, 128, 84, 60, 46};  // how blue, from the outermost ring in
    constexpr int RINGS = sizeof(AIR);
    const lv_color_t ground = ui::color(theme::INSTRUMENT);
    const auto blue = [&](int much) { return lv_color_mix(sky, ground, lv_opa_t(much)); };
    dark(pen, blue);
    for (int i = 0; i < RINGS; ++i) ring(pen, scene.r + RINGS / 2 - i, blue(AIR[i]));
    land_.draw(pen, scene.x0, scene.y0, blue(66));
  }
  // The dark of it, row by row, inside the card's round corners.
  template <class Blue> void dark(const Pen &pen, Blue blue) const {
    const Scene &s = scene;
    for (int y = std::max(0, int(s.cy - s.r)); y < std::min<float>(s.h, s.cy + s.r); ++y) {
      const float dy = y + 0.5f - s.cy, half = std::sqrt(std::max(0.0f, s.r * s.r - dy * dy));
      float from = std::max(edge(), s.cx - half), to = std::min<float>(s.w, s.cx + half);
      while (from < to && s.card(from, y + 0.5f) < 1) ++from;
      while (to > from && s.card(to, y + 0.5f) < 1) --to;
      if (to > from) pen.rect(from, y, to - from, 1, 0, blue(int(31 * s.quiet(y + 0.5f))));
    }
  }
  // One ring of the air, where it lies on the card and over the words at the foot.
  void ring(const Pen &pen, float out, lv_color_t c) const {
    const Scene &s = scene;
    const float low = s.dark_foot > 0 ? s.h - s.dark_foot * 1.4f : s.h;
    const auto seen = [&](float x, float y) { return x > edge() && y > 0 && x < s.w && y < low && s.card(x, y) >= 1; };
    if (s.r > 200) {  // hardly round, and LVGL's circles grow with what they cost: straight pieces
      constexpr int PIECE = 10;
      for (float x = edge(); x < s.w; x += PIECE) {
        const float d1 = x - s.cx, d2 = x + PIECE - s.cx;
        if (std::max(std::fabs(d1), std::fabs(d2)) >= out) continue;
        const float y1 = s.cy - std::sqrt(out * out - d1 * d1), y2 = s.cy - std::sqrt(out * out - d2 * d2);
        if (seen(x + 1, y1) && seen(std::min(x + PIECE, s.w - 1.0f), y2)) pen.line(x, y1, x + PIECE, y2, 2, c);
      }
      return;
    }
    int best = 0, first = 0, run = 0;  // its longest stretch, in degrees
    for (int a = 0; a < 720; a += 2) {
      run = seen(s.cx + out * std::cos(a * PI / 180), s.cy + out * std::sin(a * PI / 180)) ? run + 2 : 0;
      if (run > best) best = run, first = a - run + 2;
    }
    if (best) pen.arc(int(std::lround(s.cx)), int(std::lround(s.cy)), int(std::lround(out)), 2, first, first + std::min(best, 360), c);
  }
  float edge() const { return scene.beside && scene.horizon() ? scene.words_x : 0; }

  // The lights on the ground with the haze around them, and the way the station came, in one picture.
  void glow(const Atlas &map) {
    const int w = scene.w, h = scene.h;
    uint8_t *to = lights_.open(w, h);
    if (!to) return;
    std::fill(to, to + size_t(w) * h, 0);
    // Every pixel this near to a spot: light(how far right of it, how far down, what is there).
    const auto around = [&](const Spot &s, float far, auto light) {
      const int reach = int(far) + 1;
      for (int py = std::max(0, int(s.y) - reach); py <= std::min(h - 1, int(s.y) + reach); ++py)
        for (int px = std::max(0, int(s.x) - reach); px <= std::min(w - 1, int(s.x) + reach); ++px)
          light(px + 0.5f - s.x, py + 0.5f - s.y, to[size_t(py) * w + px]);
    };
    // How bright by the square of the distance, in sizes of the light: a bell, looked up.
    constexpr int FAR = 4, PARTS = 16;
    float fall[FAR * PARTS];
    for (int i = 0; i < FAR * PARTS; ++i) fall[i] = std::exp(-2.0f * i / PARTS);
    const auto bell = [&fall](float q) { return q >= FAR ? 0.0f : fall[int(q * PARTS)]; };

    scene.lights(map, [&](const Scene::Light &l) {
      const float haze = l.size * 3.2f, core = 1 / (4 * l.size * l.size), wide = 1 / (4 * haze * haze);
      const float out = 1 / (std::sqrt(l.x * l.x + l.y * l.y) + 1e-6f), nx = l.x * out, ny = l.y * out, thin = 1 / std::max(l.z, 0.22f);
      around(l.at, haze * 2, [&](float dx, float dy, uint8_t &p) {
        const float a = (dx * nx + dy * ny) * thin, b = dy * nx - dx * ny, q = a * a + b * b;  // narrow towards the edge
        p = uint8_t(std::min(255.0f, p + l.bright * (bell(q * core) + 0.20f * bell(q * wide)) * (255 - p)));
      });
    });
    const float thick = std::max(0.55f, scene.mm * (0.075f + 0.03f * scene.near));
    scene.way_round(1.2f, [&](const Spot &s, float bright, float fresh) {
      const float size = thick * (0.6f + 0.8f * fresh), one = 1 / (4 * size * size);
      around(s, size * 4, [&](float dx, float dy, uint8_t &p) { p = std::max(p, uint8_t(255 * bright * bell((dx * dx + dy * dy) * one))); });
    });
  }
  // The same as points, for a board that has no room for a second picture.
  void sparks(const Atlas &map) {
    constexpr size_t MOST = 160;
    scene.lights(map, [&](const Scene::Light &l) {
      if (l.bright <= 0.3f || sparks_.size() >= MOST) return;
      const uint8_t size = l.bright > 0.9f && scene.r > 90 ? 2 : 1;
      sparks_.push_back({int16_t(l.at.x), int16_t(l.at.y), size, uint8_t(255 * std::min(1.0f, l.bright)), 0});
    });
  }
  // And the way it came as strips, soft at its edges whatever its slope.
  void trail() {
    struct Step { Spot at; float bright, size; };
    tessera::List<Step> way;
    float x0 = 1e6f, y0 = 1e6f, x1 = 0, y1 = 0;
    scene.way_round(1.5f, [&](const Spot &s, float bright, float fresh) {
      if (bright < 0.05f) return;
      way.push_back({s, bright, 0.6f + 0.25f * fresh});
      x0 = std::min(x0, s.x), y0 = std::min(y0, s.y), x1 = std::max(x1, s.x), y1 = std::max(y1, s.y);
    });
    if (way.empty()) return trail_.fill(0, 0, [](float, float) { return 0.0f; });
    constexpr int WIDEST = 255;  // strips go no further; what falls off is the oldest of it
    x1 = std::min(x1 + 3, float(scene.w)), y1 = std::min(y1 + 3, float(scene.h));
    trail_x_ = std::max(0, int(std::max(x0 - 3, x1 - WIDEST))), trail_y_ = std::max(0, int(y0) - 3);
    tessera::List<Step> close;  // the steps that touch this row
    float row = -1;
    trail_.fill(int(x1) - trail_x_, int(y1) - trail_y_, [&](float x, float y) {
      if (y != row) {
        row = y;
        close.clear();
        for (const Step &p : way)
          if (std::fabs(p.at.y - trail_y_ - y) < 2.4f) close.push_back(p);
      }
      float most = 0;
      for (const Step &p : close) {
        const float dx = p.at.x - trail_x_ - x, dy = p.at.y - trail_y_ - y, q = (dx * dx + dy * dy) / (2 * p.size * p.size);
        if (q < 4) most = std::max(most, p.bright * std::exp(-q));
      }
      return most;
    });
  }

  // The same stars every time, few of them bright; none behind the globe, the words or the station.
  void stars() {
    stars_.clear();
    const float step = scene.mm * 3.1f, unit = std::max(1.0f, scene.mm / 6.5f);
    Dice dice{7};
    for (float y = 0; y < scene.h; y += step)
      for (float x = 0; x < scene.w; x += step) {
        const float sx = x + dice.roll() * step, sy = y + dice.roll() * step, one = dice.roll(), tint = dice.roll(), bright = one * one * one;
        star(sx, sy, (1 + 2.1f * bright) * unit, 0.24f + 0.72f * bright, tint > 0.86f ? 1 : tint < 0.2f ? 2 : 0);
      }
    if (!plough.w) return;
    // The seven stars of the Plough as they stand to each other, in degrees, and how large each is.
    static constexpr float SEVEN[][3] = {{-13.6f, 6.7f, .95f}, {-8.6f, 1.1f, .85f}, {-4.2f, 0, 1}, {1.1f, -1, .55f},
                                         {4.4f, 2.3f, .85f}, {11.3f, -.4f, .85f}, {9.5f, -5.8f, 1}};
    const float k = plough.w / 25.0f, cx = plough.x + 13.6f * k, cy = plough.y + plough.h / 2.0f;
    for (const auto &s : SEVEN) star(cx + s[0] * k, cy + s[1] * k, std::max(2.0f, s[2] * 3.2f * unit), 1, 0);
  }
  void star(float x, float y, float across, float opa, uint8_t tint) {
    const Scene &s = scene;
    const int size = std::max(1, int(std::lround(across)));
    const float globe = s.r + std::max(s.mm + size, std::min(s.r * 0.03f, s.h * 0.06f));
    if (std::hypot(x - s.cx, y - s.cy) < globe || std::hypot(x - s.iss_at.x, y - s.iss_at.y) < s.station * 0.63f) return;
    if (x < 3 || y < 3 || x > s.w - 3 || y > s.h - 3 || s.card(x - 3, y - 3) < 1 || s.card(x + 3, y + 3) < 1) return;
    const float air = s.mm * 2 + size;
    for (const Box &b : words)
      if (x > b.x - air && x < b.x + b.w + air && y > b.y - air && y < b.y + b.h + air) return;
    stars_.push_back({int16_t(x), int16_t(y), uint8_t(size), uint8_t(255 * opa), tint});
  }

  Mask air_, lights_;
  Strips land_, trail_;
  int trail_x_ = 0, trail_y_ = 0;
  Figure walls_, windows_, wings_, body_;
  Spot house_;
  tessera::List<Star> stars_, sparks_;
};

}  // namespace esphome::iss_overhead
