// Is tonight worth going outside for? The moon as it stands tonight, on a sky that is dark in both looks, and one word.
//
//   cell      the word and from when, the moon at the right
//   wide      and when the moon comes, between the two
//   block     the moon in its corner, the word on the foot, Orion where there is room for it
//   standing  the moon over the words
//   page      all of it, with the hours of the night at the foot: a star shines as bright as its hour is clear
#include "pen.h"
#include "recipes.h"

namespace esphome::recipes {
namespace {

struct Box { int x = 0, y = 0, w = 0, h = 0; };

// Made up here; in a plugin of your own these are the fields of `data`.
constexpr float LIT = 0.72f;  // the share of the moon that is lit; it wanes, so from the left
constexpr float CLEAR[] = {0.05f, 0.1f, 0.3f, 0.85f, 1, 1, 1, 0.95f, 1, 1, 0.9f, 0.8f, 0.6f};  // 18:00 to 6:00

class Night : public Drawing {
 public:
  Box moon, orion, hours;
  tessera::List<Box> words;  // where no star shines through the letters
  int stars_below = 0;       // stars from the top down to here

  // The near side of the moon: a sphere in the sun's light, with its seas where they are and its craters where the light
  // grazes them. Worked out once, when the tile is made.
  void rise() {
    const float r = moon.w / 2.0f;
    if (r < 2) return;
    // x, y and two radii; how dark.
    static const float SEA[][5] = {{-.30f, -.42f, .31f, .27f, 1}, {.22f, -.40f, .17f, .16f, 1}, {.36f, -.10f, .23f, .17f, 1},
                                   {.76f, -.28f, .08f, .11f, 1}, {.64f, .12f, .12f, .19f, .9f}, {.46f, .28f, .09f, .09f, .8f},
                                   {-.62f, -.10f, .22f, .44f, .95f}, {-.55f, .40f, .11f, .11f, 1}, {-.24f, .32f, .25f, .16f, .85f},
                                   {-.12f, -.05f, .16f, .10f, .5f}};
    // What is bright: young craters and the dust around them.
    static const float RAY[][4] = {{-.12f, .70f, .035f, .30f}, {-.33f, -.14f, .03f, .17f}, {-.62f, -.13f, .022f, .15f}, {-.12f, .70f, .34f, .09f}, {-.33f, -.14f, .12f, .10f}};
    static const float PIT[][3] = {{.12f, .42f, .07f}, {.05f, .55f, .055f}, {.2f, .62f, .06f}, {.1f, .2f, .05f}, {.22f, .8f, .05f}, {-.3f, .62f, .05f}, {.02f, .30f, .05f},
                                   {-.02f, .82f, .06f}, {.18f, .33f, .045f}, {-.45f, .66f, .05f}, {.3f, .5f, .05f}, {.08f, -.62f, .05f}};
    const float angle = std::acos(2 * LIT - 1), sx = -std::sin(angle), sz = std::cos(angle), ct = std::cos(-0.32f), st = std::sin(-0.32f);
    mask_.fill(moon.w, moon.w, [&](float px, float py) {
      const float x = (px - r) / r, y = (py - r) / r, d = std::sqrt(x * x + y * y);
      const float edge = std::clamp((1 - d) * r + 0.5f, 0.0f, 1.0f);
      if (edge <= 0) return 0.0f;
      constexpr float SHADE = 0.075f;  // the dark side, lit by the earth
      // Its own axes: the moon leans a little, and the light with it. `t` is how high the sun stands there.
      const float mx = x * ct - y * st, my = x * st + y * ct, z = std::sqrt(std::max(0.0f, 1 - d * d)), t = mx * sx + z * sz;
      if (t < -0.06f) return edge * SHADE;
      const float rough = noise(mx * 14 + 5, my * 14 + 8), wx = mx + .16f * noise(mx * 5 + 9, my * 5 + 3) + .05f * rough,
                  wy = my + .16f * noise(mx * 5 + 31, my * 5 + 17) + .05f * noise(mx * 14 + 50, my * 14 + 40);
      float land = 1;
      for (const auto &s : SEA) {
        const float a = (wx - s[0]) / s[2], b = (wy - s[1]) / s[3], q = a * a + b * b;
        if (q < 6) land *= 1 - s[4] / (1 + q * q * q * q);
      }
      float glow = 0, pits = 0;
      for (const auto &c : RAY) {
        const float a = (mx - c[0]) / c[2], b = (my - c[1]) / c[2], q = a * a + b * b;
        if (q < 6) glow += c[3] * std::exp(-q);
      }
      const float grazed = std::max(0.0f, 1 - std::fabs(t - .2f) / .35f);
      for (const auto &c : PIT) {
        const float a = (mx - c[0]) / c[2], b = (my - c[1]) / c[2], q = a * a + b * b;
        if (q < 2.4f) pits += a * sx * std::exp(-q * 1.5f);
      }
      const float light = std::clamp((t + .05f * rough) / .26f, 0.0f, 1.0f), soft = light * light * (3 - 2 * light);
      const float own = .90f - .27f * (1 - land) + glow + .10f * rough * (.5f + .5f * land) + .7f * grazed * pits;
      return edge * (SHADE + (own * (.84f + .16f * z) - SHADE) * soft);
    });
  }

 protected:
  void paint(const Pen &pen) override {
    const lv_color_t ink = ui::color(theme::INSTRUMENT_INK), ground = ui::color(theme::INSTRUMENT);
    field(pen, ink);
    if (orion.h) constellation(pen, ink);
    mask_.draw(pen, moon.x, moon.y, lv_color_mix(ui::hue(Hue::YELLOW), ink, 52));
    for (int i = 0; hours.w && i < 13; ++i) {
      const int size = std::max(3, int(lroundf(hours.h * (0.28f + 0.72f * CLEAR[i])))) | 1;
      pen.disc(hours.x + hours.h / 2.0f + (hours.w - hours.h) * i / 12.0f, hours.y + hours.h / 2.0f, size,
               lv_color_mix(ink, ground, 50 + int(205 * CLEAR[i])));
    }
  }

 private:
  // Smooth noise around 0, half up and half down: the ground's roughness.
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
  // The same stars every night, so a repaint moves none of them.
  void field(const Pen &pen, lv_color_t ink) const {
    const int w = lv_obj_get_width(obj_), step = ui::mm(7);
    uint32_t seed = 7;
    const auto next = [&seed](int n) { return int((seed = seed * 1103515245u + 12345u) >> 16) % std::max(1, n); };
    for (int y = 0; y < stars_below; y += step)
      for (int x = 0; x < w; x += step) {
        const int sx = x + next(step), sy = y + next(step), size = 1 + (next(5) == 0) + (ui::px(4) > 4), pale = 60 + next(130);
        if (sx >= w - size || sy >= stars_below - size) continue;
        const float dx = sx - moon.x - moon.w / 2.0f, dy = sy - moon.y - moon.w / 2.0f;
        if (dx * dx + dy * dy < moon.w * moon.w * 0.31f) continue;
        bool free = true;
        for (const Box &b : words) free &= sx < b.x - 4 || sx > b.x + b.w + 4 || sy < b.y - 4 || sy > b.y + b.h + 4;
        if (free) pen.disc(sx, sy, size, ink, pale);
      }
  }
  // Orion as it hangs in the south: its stars by their places in the sky, larger as they shine brighter.
  void constellation(const Pen &pen, lv_color_t ink) const {
    static const float STAR[][3] = {{-5.1f, -7.4f, 1}, {5.1f, 8.2f, 1.1f}, {2.4f, -6.4f, .75f}, {.7f, .3f, .7f},
                                    {-.4f, 1.2f, .8f}, {-1.5f, 1.9f, .78f}, {-3.2f, 9.7f, .7f}, {-.1f, -9.9f, .42f}};
    static const uint8_t LINE[][2] = {{7, 0}, {7, 2}, {0, 2}, {0, 5}, {2, 3}, {3, 4}, {4, 5}, {5, 6}, {3, 1}, {6, 1}};
    const float k = orion.h / 21.0f, cx = orion.x + orion.w / 2.0f, cy = orion.y + orion.h / 2.0f;
    const lv_color_t thread = lv_color_mix(ink, ui::color(theme::INSTRUMENT), 54);
    for (const auto &l : LINE)
      pen.line(cx + STAR[l[0]][0] * k, cy + STAR[l[0]][1] * k, cx + STAR[l[1]][0] * k, cy + STAR[l[1]][1] * k, std::max(1, ui::px(1)), thread);
    for (int i = 0; i < 8; ++i) {
      const int size = std::max(3, int(lroundf(STAR[i][2] * orion.h * 0.055f))) | 1;
      // Betelgeuse is red and Rigel is blue, to the naked eye too.
      const lv_color_t c = i == 0 ? lv_color_mix(ui::hue(Hue::ORANGE), ink, 120) : i == 1 ? lv_color_mix(ui::hue(Hue::BLUE), ink, 70) : ink;
      pen.disc(cx + STAR[i][0] * k, cy + STAR[i][1] * k, size, c);
    }
  }
  Mask mask_;
};

class Sky : public tessera::Tile {
 public:
  explicit Sky(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width;
    h_ = c.height;
    shape_ = shape_of(w_, h_, c.full);
    parent_ = c.parent;
    ui::set_card_color(tessera::CardColor::INSTRUMENT);
    night_.make(parent_);
    night_.place(0, 0, w_, h_);
    const bool flat = shape_ == Shape::CELL || shape_ == Shape::WIDE;
    name_ = say("tonight", flat ? Font::BODY : Font::TITLE, flat ? theme::MUTED : theme::INK);
    hero_.make(parent_, theme::INK, theme::INSTRUMENT_INK);
    if (flat) flat_tile();
    else if (shape_ == Shape::BLOCK) block();
    else if (shape_ == Shape::STANDING) standing();
    else page();
    night_.rise();
  }
  void on_theme() override { night_.again(); }

 private:
  const char *text(const char *key) const { return plugin_->text(key); }
  lv_obj_t *say(const char *key, Font font, theme::Role role = theme::MUTED) {
    lv_obj_t *l = ui::label(parent_, font, role);
    ui::set_text(l, text(key));
    return l;
  }
  static int moon_most(int d) { return std::min(d, int(std::sqrt(float(Mask::most())))); }
  int wide(const char *key, Font font) const { return ui::text_width(text(key), font); }

  void flat_tile() {
    const int d = moon_most(std::min(h_, w_ * 45 / 100));
    night_.moon = {w_ - d, (h_ - d) / 2, d, d};
    const int room = shape_ == Shape::WIDE ? w_ * 37 / 100 : w_ - d - ui::mm(2);
    ui::put(name_, 0, 0, room);
    if (roomy(h_)) ui::put(say("from", Font::BODY), 0, -1, room);
    const int foot = under_hero(h_), head = ui::cap_height(Font::BODY) + ui::px(shape_ == Shape::WIDE ? 13 : 8);
    hero_.fit(text("clear"), room, h_ - head - foot);
    hero_.put(0, h_ - foot - hero_.height());
    if (shape_ != Shape::WIDE) return;
    // The second question, when the moon comes, on the two lines the words at the left stand on.
    const int x = w_ * 41 / 100;
    auto *quiet = say("moonrise", Font::BODY);
    ui::put(quiet, x, 0);
    auto *at = ui::value(parent_, Font::VALUE);
    const Font face = ui::fit("22:40", w_ - d - x - ui::mm(4), hero_.height() + 1);
    ui::set_value_font(at, face);
    ui::set_value(at, "22:40");
    ui::set_color(at, theme::INK);
    ui::put(at, x, h_ - foot - ui::cap_height(face));
    if (roomy(h_)) ui::put(say("phase", Font::BODY), x, -1);
  }

  void block() {
    const Font small = w_ >= ui::mm(40) ? Font::BODY_LARGE : Font::BODY;
    const int d = moon_most(std::min(h_ * 68 / 100, w_ * 56 / 100));
    night_.moon = {w_ - d, 0, d, d};
    ui::put(name_, 0, 0, w_ - d - ui::mm(2));
    const bool more = w_ >= ui::mm(40);
    const int foot = h_ - ui::cap_height(small);
    ui::put(say("from", small), 0, -1);
    if (more) {
      const int side = wide("rises", small);
      ui::put(say("rises", small), w_ - side, -1, side + 1);
    }
    hero_.fit(text("clear"), w_ * (more ? 40 : 50) / 100, h_ * 24 / 100);
    const int top = foot - ui::mm(2) - ui::px(2) - hero_.height();
    hero_.put(0, top);
    sky_over({0, 0, wide("tonight", Font::TITLE), ui::cap_height(Font::TITLE)}, top - ui::mm(2));
    // Orion between the name and the word, when that leaves it a size to be seen at.
    const int from = ui::cap_height(Font::TITLE) + ui::mm(2), high = top - ui::mm(3) - from;
    if (high >= ui::mm(12) && w_ - d >= high) night_.orion = {(w_ - d - high * 6 / 10) / 2, from, high * 6 / 10, high};
  }

  void standing() {
    const int small = ui::cap_height(Font::BODY);
    ui::put(name_, 0, 0, w_);
    ui::put(say("from", Font::BODY), 0, -1, w_);
    hero_.fit(text("clear"), w_ * 70 / 100, h_ * 16 / 100);
    const int top = h_ - small - ui::mm(2) - hero_.height();
    hero_.put(0, top);
    const int head = ui::cap_height(Font::TITLE) + ui::mm(2), room = top - ui::mm(3) - head;
    const int d = moon_most(std::min(w_, room));
    night_.moon = {(w_ - d) / 2, head + (room - d) / 2, d, d};
    sky_over({0, 0, wide("tonight", Font::TITLE), ui::cap_height(Font::TITLE)}, top - ui::mm(2));
  }

  void page() {
    // The hours of the night on the foot.
    static const char *const HOUR[] = {"18:00", "21:00", "0:00", "3:00", "6:00"};
    const int quiet = ui::cap_height(Font::BODY), star = std::max(ui::px(9), ui::mm(w_ >= ui::mm(120) ? 3 : 2));
    night_.hours = {0, h_ - quiet - ui::mm(2) - ui::px(2) - star, w_, star};
    for (int i = 0; i < 5; ++i) {
      auto *l = ui::label(parent_, Font::BODY, theme::MUTED);
      ui::set_text(l, HOUR[i]);
      const int own = ui::text_width(HOUR[i], Font::BODY);
      ui::put(l, std::clamp(star / 2 + (w_ - star) * i / 4 - own / 2, 0, w_ - own), -1);
    }
    // What their light says.
    const int named = night_.hours.y - ui::mm(2) - ui::px(2) - quiet;
    ui::put(say("by_hour", Font::BODY), 0, named);
    const int below = named - ui::mm(5);  // the foot of everything over the hours
    const Font small = w_ >= ui::mm(120) ? Font::HEADLINE : Font::BODY_LARGE;
    const int line = ui::cap_height(small), note = 2 * line + ui::mm(1) + ui::px(4);
    ui::put(name_, 0, 0);
    if (w_ * 100 > h_ * 105) {
      const int d = moon_most(std::min(below, w_ * 52 / 100)), left = w_ - d - ui::mm(4);
      night_.moon = {w_ - d, (below - d) / 2, d, d};
      hero_.fit(text("clear"), std::min(left, w_ * 40 / 100), below * 24 / 100);
      int y = hero_.put(0, ui::cap_height(Font::TITLE) + ui::mm(3));
      const bool whole = wide("until", small) <= left;
      auto *said = say(whole ? "until" : "from", small);
      y = ui::put(said, 0, y + ui::mm(2) + ui::px(3));
      const int top = below - note;
      const int high = below - y - ui::mm(6);
      if (high >= ui::mm(16) && left >= ui::mm(50)) {
        const int across = high * 58 / 100;
        night_.orion = {0, below - high, across, high};
        const int x = across + ui::mm(4);
        two("orion", "south", x, top, small);
        const int second = x + wide("south", small) + ui::mm(8);
        if (second + wide("rises", small) <= left) two("phase", "rises", second, top, small);
      } else two("phase", "rises", 0, top, small);
      night_.words.push_back({0, 0, std::max(hero_.width(), wide(whole ? "until" : "from", small)), y});
      night_.words.push_back({0, top, left, note});
    } else {
      hero_.fit(text("clear"), w_ * 60 / 100, h_ * 11 / 100);
      int y = hero_.put(0, ui::cap_height(Font::TITLE) + ui::mm(3));
      y = ui::put(say("until", small), 0, y + ui::mm(2) + ui::px(3), w_);
      const int top = below - note, room = top - y - ui::mm(8);
      const int d = moon_most(std::min(w_ * 94 / 100, room));
      night_.moon = {(w_ - d) / 2, y + ui::mm(4) + (room - d) / 2, d, d};
      two("phase", "rises", 0, top, small);
      two("full_moon", "", w_ / 2 + ui::mm(2), top, small, "22 January");
      night_.words.push_back({0, 0, w_, y});
      night_.words.push_back({0, top, w_, note});
    }
    night_.stars_below = named - ui::mm(2);
  }
  // What it is over what there is to know of it.
  void two(const char *what, const char *more, int x, int y, Font font, const char *said = nullptr) {
    auto *a = say(what, font, theme::INK);
    auto *b = ui::label(parent_, font, theme::MUTED);
    ui::set_text(b, said ? said : text(more));
    y = ui::put(a, x, y);
    ui::put(b, x, y + ui::mm(1) + ui::px(4));
  }
  void sky_over(const Box &name, int below) {
    night_.words.push_back(name);
    night_.stars_below = below;
  }

  const tessera::Plugin *plugin_;
  lv_obj_t *parent_{}, *name_{};
  int w_ = 0, h_ = 0;
  Shape shape_ = Shape::CELL;
  Night night_;
  BigWord hero_;
};

}  // namespace

tessera::Tile *sky(const tessera::Plugin *plugin) { return new Sky(plugin); }

}  // namespace esphome::recipes
