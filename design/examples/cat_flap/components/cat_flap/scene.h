#pragma once
// Where the cat is, painted: on her fence in front of the moon or the sun, or asleep in her basket; the stars of a night,
// and the line of her day. One object as large as the tile.
//
// She is cut out of the light behind her and not laid over it: one mask, one colour, and the edge of her fur is as soft in
// both looks. The full moon has its seas where they are and is a little round; everything else is flat.
#include <memory>
#include "cat.h"
#include "pen.h"

namespace esphome::cat_flap {

enum class Place : uint8_t { MOON, SUN, BASKET };
struct Trip { int from, to; };  // minutes since midnight; to = 0 for none
constexpr int TRIPS = 4, MIDNIGHT = 24 * 60;

class Scene : public Drawing {
 public:
  struct Box { int x = 0, y = 0, w = 0, h = 0; };

  lv_color_t ground{};  // the card's own colour, which cannot be asked for while the glass is drawn

  // Begins again: nothing on the glass, and the masks' memory given back.
  void clear(Place place) {
    place_ = place;
    light_.drop(), cat_.drop();
    words_.clear();
    day_ = {};
    stars_to_ = 0;
  }
  // The moon or the sun, `d` across, with her in front of it. Before the large word of the tile is made, which takes the memory this leaves.
  void round(int x, int y, int d) {
    at_ = {x, y, d, d};
    OnFence her(d);
    const float r = d / 2.0f;
    if (place_ == Place::MOON) moon(d);
    else light_.fill(d, d, [r](float px, float py) { return r - std::hypot(px - r, py - r) + 0.5f; });
    if (light_.made()) light_.change([&](float px, float py, float now) { return now * (1 - her(px, py)); });
    else plain_.fill(d, d, [&](float px, float py) { return std::hypot(px - r, py - r) < r ? her(px, py) : 0.0f; });
    again();
  }
  // Her basket on the foot of this room and at its right edge, or in its middle: as wide as the room's height lets it.
  void basket(const Box &room, bool middle = false) {
    const int w = std::min({room.w, int(room.h / BASKET), int(std::sqrt(most() / BASKET)) - 1}), h = int(std::ceil(w * BASKET));
    at_ = {room.x + (room.w - w) / (middle ? 2 : 1), room.y + room.h - h, w, h};
    // Where masks are scarce only she has one: the basket is flat, so strips do.
    cat_.fill(w, h, Asleep(w));
    if (!cat_.made()) plain_.fill(w, h, Asleep(w));
    if (ui::pictures()) light_.fill(w, h, Basket(w));
    if (!light_.made()) wicker_.fill(w, h, Basket(w));
    again();
  }
  // The line of her day, midnight to midnight, in this box.
  void day(const Box &line, const Trip (&trips)[TRIPS], int now) {
    day_ = line, now_ = now;
    std::copy(trips, trips + TRIPS, trips_);
  }
  // Stars from the top down to here, on a night; and where words stand, so that none lies behind a letter.
  void stars(int to) { stars_to_ = to; }
  void keep_free(const Box &words) { words_.push_back(words); }

  // The most pixels her picture may take. Of the 16 KB a board without PSRAM has for all masks, the large word needs a third.
  static int most() { return ui::pictures() ? Mask::most() : 10 * 1024; }

 protected:
  void paint(const Pen &pen) override {
    const lv_color_t black = ui::color(theme::INSTRUMENT);
    if (place_ == Place::BASKET) {
      // Her basket is quieter than she is: its own orange, taken towards the card.
      const lv_color_t wicker = lv_color_mix(ui::pigment(Hue::ORANGE), ground, 178);
      if (light_.made()) light_.draw(pen, at_.x, at_.y, wicker);
      else wicker_.draw(pen, at_.x, at_.y, wicker);
      if (cat_.made()) cat_.draw(pen, at_.x, at_.y, black);
      else plain_.draw(pen, at_.x, at_.y, black);
    } else {
      const float x = at_.x + at_.w / 2.0f, y = at_.y + at_.w / 2.0f;
      if (place_ == Place::MOON) field(pen, ui::color(theme::INSTRUMENT_INK));  // the night behind it is her colour already
      else if (light_.made()) pen.disc(x, y, at_.w - 4, black);                 // by day that has to be put there
      const lv_color_t light = place_ == Place::MOON ? moonlight() : sunlight();
      if (light_.made()) {
        light_.draw(pen, at_.x, at_.y, light);
      } else {  // no memory for it: a plain disc, and she as strips over it
        pen.disc(x, y, at_.w, light);
        plain_.draw(pen, at_.x, at_.y, black);
      }
    }
    if (day_.w) hours(pen);
  }

 private:
  static lv_color_t moonlight() { return lv_color_mix(ui::hue(Hue::YELLOW), ui::color(theme::INSTRUMENT_INK), 76); }
  static lv_color_t sunlight() { return lv_color_mix(ui::pigment(Hue::YELLOW), ui::color(theme::INSTRUMENT_INK), 140); }

  // The full moon with its seas.
  void moon(int d) {
    // The seas are soft, so they are worked out for one pixel in many and spread over those between: on a page of a 10-inch
    // screen that is a thirtieth of the work.
    const int step = std::max(2, d / (ui::pictures() ? 90 : 40)), n = d / step + 2;
    const std::unique_ptr<uint8_t, void (*)(void *)> room(static_cast<uint8_t *>(roomy::allocate(size_t(n) * n)), roomy::release);
    uint8_t *seas = room.get();
    if (!seas) return;
    for (int j = 0; j < n; ++j)
      for (int i = 0; i < n; ++i) seas[j * n + i] = uint8_t(255 * sea(2.0f * i * step / d - 1, 2.0f * j * step / d - 1));
    const float r = d / 2.0f, part = 1.0f / step;
    light_.fill(d, d, [&](float px, float py) {
      const float x = (px - r) / r, y = (py - r) / r, far = x * x + y * y;
      const float edge = std::clamp((1 - std::sqrt(far)) * r + 0.5f, 0.0f, 1.0f);
      if (edge <= 0) return 0.0f;
      const int i = int(px * part), j = int(py * part);
      const float u = px * part - i, v = py * part - j;
      const uint8_t *a = seas + j * n + i, *b = a + n;
      const float dark = ((a[0] * (1 - u) + a[1] * u) * (1 - v) + (b[0] * (1 - u) + b[1] * u) * v) / 255.0f;
      return edge * (1 - .15f * dark) * (.90f + .10f * std::sqrt(std::max(0.0f, 1 - far)));  // a little darker to its edge
    });
  }
  // How deep in one of the moon's seas this lies, 0 to 1; x and y from -1 to 1 over its face.
  static float sea(float x, float y) {
    // Where the largest are: their middles, how wide and high, how dark.
    static constexpr float SEA[][5] = {{-.30f, -.42f, .31f, .27f, 1}, {.22f, -.40f, .17f, .16f, 1}, {.36f, -.10f, .23f, .17f, 1},
                                       {.76f, -.28f, .08f, .11f, 1}, {.64f, .12f, .12f, .19f, .9f}, {.46f, .28f, .09f, .09f, .8f},
                                       {-.62f, -.10f, .22f, .44f, .95f}, {-.55f, .40f, .11f, .11f, 1}, {-.24f, .32f, .25f, .16f, .85f}};
    if (x * x + y * y >= 1.2f) return 0;
    const float nx = .8f * x - .6f * y, ny = .6f * x + .8f * y;  // the noise lies askew, so its squares do not show
    const float wx = x + .13f * noise(nx * 4 + 9, ny * 4 + 3) + .06f * noise(nx * 11 + 5, ny * 11 + 8),
                wy = y + .13f * noise(nx * 4 + 31, ny * 4 + 17) + .06f * noise(nx * 11 + 50, ny * 11 + 40);
    float land = 1;
    for (const auto &s : SEA) {
      const float a = (wx - s[0]) / s[2], b = (wy - s[1]) / s[3], q = a * a + b * b;
      if (q < 9) land *= 1 - s[4] / (1 + q * q * q);
    }
    return 1 - land;
  }
  // Smooth noise, half up and half down: the ground's roughness.
  static float noise(float x, float y) {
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

  // What is still to come is thin, and on what is over lie the hours outside.
  void hours(const Pen &pen) const {
    const auto at = [this](int minutes) { return day_.x + day_.w * minutes / float(MIDNIGHT); };
    const bool night = place_ == Place::MOON;
    const lv_color_t rest = night ? ui::color(theme::INSTRUMENT_LINE) : lv_color_mix(ui::hue(place_ == Place::SUN ? Hue::BLUE : Hue::ORANGE), ground, 90);
    const lv_color_t full = night ? moonlight() : ui::color(theme::INK);
    const int thin = std::max(2, day_.h / 4);
    pen.rect(day_.x, day_.y + (day_.h - thin) / 2, day_.w, thin, LV_RADIUS_CIRCLE, rest);
    pen.rect(day_.x, day_.y, at(now_) - day_.x, day_.h, LV_RADIUS_CIRCLE, rest);
    for (const Trip &t : trips_)
      if (t.to) pen.rect(at(t.from), day_.y, std::max<float>(day_.h, at(t.to) - at(t.from)), day_.h, LV_RADIUS_CIRCLE, full);
  }

  // One star somewhere in every square of 7 mm. The same seed at every paint, so none of them ever moves.
  void field(const Pen &pen, lv_color_t ink) const {
    const int w = lv_obj_get_width(obj_), step = ui::mm(7);
    uint32_t seed = 11;
    const auto next = [&seed](int n) { return int((seed = seed * 1103515245u + 12345u) >> 16) % std::max(1, n); };
    for (int y = 0; y < stars_to_; y += step)
      for (int x = 0; x < w; x += step) {
        const int sx = x + next(step), sy = y + next(step), size = 1 + (next(5) == 0) + (ui::px(4) > 4), pale = 100 + next(140);
        if (sx < w - size && sy < stars_to_ - size && free(sx, sy)) pen.disc(sx, sy, size, ink, pale);
      }
  }
  bool free(int x, int y) const {
    const float dx = x - at_.x - at_.w / 2.0f, dy = y - at_.y - at_.w / 2.0f;
    if (dx * dx + dy * dy < at_.w * at_.w * 0.31f) return false;  // the moon, and a little air round it
    const int air = ui::mm(2);  // nearer to a word a star reads as its full stop
    for (const Box &b : words_)
      if (x >= b.x - air && x <= b.x + b.w + air && y >= b.y - air && y <= b.y + b.h + air) return false;
    return true;
  }

  Place place_ = Place::MOON;
  Box at_, day_;            // where she is, and the line of her day
  int stars_to_ = 0, now_ = 0;
  Trip trips_[TRIPS]{};
  tessera::List<Box> words_;
  Mask light_, cat_;        // the moon, the sun or the basket; the cat asleep in it
  Strips plain_, wicker_;   // she and her basket where there is no mask for them
};

}  // namespace esphome::cat_flap
