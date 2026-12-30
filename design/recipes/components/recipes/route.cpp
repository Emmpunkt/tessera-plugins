// A way with something on it: the road to work with its jam, a parcel and its stops, a run, a train. The drawing is the way
// itself, from the first corner to the last. One stretch of it stands out, and that is what the words are about.
//
//   flat   the words at the left, the way at the right; where that would be a stamp, the words alone
//   tall   the way runs through the whole tile: the answer in the bay over the stretch, where that is in the bay under it
#include "pen.h"
#include "recipes.h"

namespace esphome::recipes {
namespace {

struct Point { float x, y; };

// Made up here, and all there is to change; in a plugin of your own these are the fields of `data`.
struct Trip {
  // The corners, as shares of the room, each level with the one before it or straight over or under it. The round bends come
  // by themselves. A narrow tile leaves out the first and the last, and spreads the others over its width.
  Point corner[6] = {{0, 1}, {.22f, 1}, {.22f, .5f}, {.8f, .5f}, {.8f, 0}, {1, 0}};
  int stretch = 2;                   // what stands out: the level piece after this corner,
  float from = .16f, to = .84f;      // from here to here on it
  Hue hue = Hue::RED;
  // What is on the way, as shares of its length. On the stretch they stand one behind the other, by themselves.
  float things[13] = {.02f, .08f, .15f, .2f, .27f, .32f, .37f, .63f, .69f, .77f, .82f, .9f, .97f};
  uint32_t start = 0xF02DC, end = 0xF00D6;  // icons at both ends: a house, an office
  const char *value = "47", *unit = "min", *place = "A2, Vinkeveen";
};

class Way : public Drawing {
 public:
  Trip trip;
  Point p[6]{};  // the corners in pixels
  int count = 0, leg = 0, band = 8, off = 0;  // the band is `band` wide and stops `off` before both ends, where an icon is

  void corners(float x, float y, float w, float h, bool narrow) {
    const Point *c = trip.corner + narrow;
    count = int(std::size(trip.corner)) - 2 * narrow;
    leg = trip.stretch - narrow;
    const float low = std::min(c[0].x, c[count - 1].x), wide = std::max(.01f, std::fabs(c[count - 1].x - c[0].x));
    for (int i = 0; i < count; ++i) p[i] = {std::round(x + (c[i].x - low) / wide * w), std::round(y + c[i].y * h)};
  }
  // Its straights and its quarter bends, all of one radius: `most`, or what the shortest piece leaves.
  void build(int most) {
    const auto far = [&](int i) { return std::fabs(p[i + 1].x - p[i].x) + std::fabs(p[i + 1].y - p[i].y); };
    const auto towards = [&](int i) { const float l = std::max(1.0f, far(i)); return Point{(p[i + 1].x - p[i].x) / l, (p[i + 1].y - p[i].y) / l}; };
    float r = most;
    for (int i = 0; i + 1 < count; ++i) r = std::min(r, std::floor(far(i) * (i && i + 2 < count ? .5f : .9f)));
    pieces_.clear();
    length_ = 0;
    for (int i = 0; i + 1 < count; ++i) {
      const Point u = towards(i);
      const bool bends = i + 2 < count;
      const float in = i ? r : 0, rest = std::max(0.0f, far(i) - in - (bends ? r : 0));
      if (i == leg) from_ = length_ + rest * trip.from, to_ = length_ + rest * trip.to;
      pieces_.push_back({p[i].x + u.x * in, p[i].y + u.y * in, u.x, u.y, rest, 0, 0});
      length_ += rest;
      if (!bends) break;
      const Point v = towards(i + 1);
      pieces_.push_back({p[i + 1].x + (v.x - u.x) * r, p[i + 1].y + (v.y - u.y) * r, u.x * v.y > u.y * v.x ? 1.0f : -1.0f, 0, r * 1.5708f, r, std::atan2(-v.y, -v.x)});
      length_ += r * 1.5708f;
    }
    again();
  }

 protected:
  void paint(const Pen &pen) override {
    const lv_color_t ground = ui::color(theme::TRACK), hue = ui::hue(trip.hue);
    piece(pen, off, length_ - off, band, ground);
    piece(pen, from_, to_, band, lv_color_mix(hue, ground, 56));
    // A thing is a short piece of the way itself, so it bends where the way does. One that has no room is left out, and on a
    // thin way one in a bend too: it would be a smudge.
    const int wide = std::max(4, band * 46 / 100) & ~1;
    const float half = band * .43f - wide / 2.0f, room = band * 1.12f;
    float last = off - room;
    for (float share : trip.things) {
      const float s = share * length_;
      if (s - last < 2 * room || s + band > length_ - off || (s > from_ - 2 * room && s < to_ + 2 * room) || (band < ui::mm(2) && bends(s))) continue;
      piece(pen, s - half, s + half, wide, ui::hue(Hue::GREY));
      last = s;
    }
    const float all = to_ - from_ + band * .88f;
    const int many = std::max(3, int(all / room));
    for (int i = 0; i < many; ++i) {
      const float s = from_ - band * .44f + all * (i + .5f) / many;
      piece(pen, s - half, s + half, wide, hue);
    }
  }

 private:
  // A straight from x, y in the direction dx, dy; or a bend around x, y with radius r, from `angle`, clockwise where dx is 1.
  struct Piece { float x, y, dx, dy, length, r, angle; };

  bool bends(float s) const {
    for (const Piece &q : pieces_) {
      if (s <= q.length) return q.r;
      s -= q.length;
    }
    return false;
  }
  // The way from one distance to another, with round ends.
  void piece(const Pen &pen, float from, float to, int wide, lv_color_t c) const {
    float s = 0;
    for (const Piece &q : pieces_) {
      const float a = std::max(0.0f, from - s), b = std::min(q.length, to - s);
      const auto spot = [&](float at) {
        const float t = q.r ? q.angle + q.dx * at / q.r : 0;
        return q.r ? Point{q.x + q.r * std::cos(t), q.y + q.r * std::sin(t)} : Point{q.x + q.dx * at, q.y + q.dy * at};
      };
      if (b >= a) {
        const Point one = spot(a), two = spot(b);
        const float f = (q.angle + q.dx * a / std::max(1.0f, q.r)) * 57.29578f, t = (q.angle + q.dx * b / std::max(1.0f, q.r)) * 57.29578f;
        if (q.r) pen.arc(q.x, q.y, q.r + wide / 2, wide, std::min(f, t), std::max(f, t), c);
        else if (b > a) pen.rect(std::min(one.x, two.x) - (q.dy ? wide / 2 : 0), std::min(one.y, two.y) - (q.dx ? wide / 2 : 0),
                                 q.dy ? wide : b - a, q.dx ? wide : b - a, 0, c);
        if (from >= s) pen.disc(one.x, one.y, wide, c);
        if (to <= s + q.length) pen.disc(two.x, two.y, wide, c);
      }
      s += q.length;
    }
  }

  tessera::List<Piece> pieces_;
  float length_ = 0, from_ = 0, to_ = 0;
};

class Route : public tessera::Tile {
 public:
  explicit Route(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width;
    h_ = c.height;
    tall_ = h_ >= ui::mm(20) || (h_ >= ui::mm(12) && w_ * 10 < h_ * 16);
    way_.make(c.parent);
    way_.place(0, 0, w_, h_);
    if (h_ >= ui::mm(24)) {
      start_ = ui::badge(c.parent, way_.trip.start, Hue::GREY, true);
      end_ = ui::badge(c.parent, way_.trip.end, Hue::GREY, true);
    }
    name_ = ui::label(c.parent, tall_ ? Font::TITLE : Font::BODY, tall_ ? theme::INK : theme::MUTED);
    if (tall_) hero_.make(c.parent);
    else time_ = ui::value(c.parent, Font::VALUE);
    for (auto *l : {&more_, &place_, &why_}) *l = ui::label(c.parent, Font::BODY, theme::MUTED);
  }

  void on_state(JsonObjectConst) override {
    ui::set_text(name_, plugin_->text("to_work"));
    tall_ ? tall() : flat();
  }
  void on_theme() override { way_.again(); }

 private:
  // The longest of these sentences that fits; none of them, no label.
  void say(lv_obj_t *label, std::initializer_list<const char *> keys, Font font, int width) {
    ui::set_font(label, font);
    const char *fits = nullptr;
    for (const char *key : keys)
      if (!fits && ui::text_width(plugin_->text(key), font) <= width) fits = key;
    ui::show(label, fits);
    if (fits) ui::set_text(label, plugin_->text(fits));
  }
  void flat() {
    const Trip &t = way_.trip;
    const int gap = ui::mm(3), foot = under_hero(h_), over = ui::cap_height(Font::BODY) + ui::mm(1) + ui::px(4);
    int text = std::max(w_ * (w_ > 3 * h_ ? 34 : 50) / 100, ui::value_width(t.value, t.unit, Font::HEADLINE));
    const int wide = w_ - text - gap, band = way_.band = (ui::mm(1) + ui::px(3)) & ~1;
    const bool drawn = wide >= std::max(ui::mm(8), h_ * 3 / 4);
    if (!drawn) text = w_;
    ui::put(name_, 0, 0, text);
    const Font face = ui::fit(t.value, text, h_ - over - foot, t.unit);
    ui::set_value_font(time_, face);
    ui::set_value(time_, t.value, t.unit);
    ui::put(time_, 0, h_ - foot - ui::cap_height(face));
    say(more_, {"longer", "longer_short"}, Font::BODY, text);
    ui::set_color(more_, t.hue);
    ui::put(more_, 0, ui::FOOT, text);
    // Where there is no line for how much longer, the answer itself says that it is.
    if (!foot) ui::show(more_, false), ui::set_color(time_, t.hue);
    way_.show(drawn);
    way_.corners(text + gap + band / 2, band / 2, wide - band, h_ - band, wide * 10 < h_ * 20);
    way_.build(h_ / 5);
  }

  void tall() {
    const Trip &t = way_.trip;
    const bool narrow = w_ < ui::mm(40) || w_ * 13 < h_ * 10, wall = w_ >= ui::mm(110) && h_ >= ui::mm(70);  // read from across the room
    const int low = std::min(w_, h_), near = ui::mm(1);
    const int side = start_ ? std::max<int>(lv_obj_get_style_height(start_, LV_PART_MAIN), h_ >= ui::mm(48) ? ui::mm(8) : 0) : 0;
    const int band = way_.band = (side ? std::max(ui::mm(2) + ui::px(2), low * 6 / 100) : near + ui::px(3)) & ~1, edge = std::max(side, band) / 2;
    const int most = std::max(band * 12 / 10, low * 10 / 100);
    way_.off = side ? side / 2 + near + band / 2 : 0;
    way_.corners(edge, edge, w_ - 2 * edge, h_ - 2 * edge, narrow);
    for (auto [icon, at] : {std::pair{start_, way_.p[0]}, {end_, way_.p[way_.count - 1]}}) {
      if (!icon) continue;
      lv_obj_set_size(icon, side, side);
      lv_obj_set_pos(icon, at.x - side / 2, at.y - side / 2);
    }
    // From the foot up: the stretch lies as low as the words under it and the bend before it let it.
    const Font line = wall ? Font::VALUE : h_ >= ui::mm(70) ? Font::HEADLINE : w_ < ui::mm(28) ? Font::BODY : Font::TITLE;
    const Font small = wall ? Font::HEADLINE : h_ >= ui::mm(40) ? Font::BODY_LARGE : Font::BODY;
    const int under = band / 2 + ui::mm(side ? 3 : 2), step = near + ui::px(5);
    int y = h_ - (side ? ui::cap_height(small) + step : 0) - ui::cap_height(line);
    Point &a = way_.p[way_.leg], &b = way_.p[way_.leg + 1];
    a.y = b.y = std::min(y - under, narrow ? h_ - side - near - band / 2 - most : h_);
    way_.build(most);
    // Under it: where it is, in its hue, and why.
    const int x = int(a.x) + (narrow ? edge : band / 2) + ui::mm(side ? 3 : 2);
    ui::set_font(place_, line);
    ui::set_text(place_, t.place);
    ui::set_color(place_, t.hue);
    ui::put(place_, x, y, w_ - x);
    say(why_, {"accident", "accident_short"}, small, w_ - x);
    ui::put(why_, x, ui::FOOT, w_ - x);
    if (!side) ui::show(why_, false);
    // Over it all the room is the answer's. It is as large as it goes, so its unit begins the line under it.
    const int across = int(b.x) - (narrow ? edge : band / 2) - ui::mm(2);
    ui::set_font(name_, wall ? Font::HEADLINE : Font::TITLE);
    y = ui::put(name_, 0, 0, across);
    const int air = std::max(ui::mm(side ? 2 : 1) + ui::px(2), h_ * 4 / 100);
    hero_.fit(t.value, across, std::min(int(a.y) - under - y - 2 * air - ui::cap_height(small), h_ * 55 / 100));
    y = hero_.put(0, y + air);
    say(more_, {"min_longer_usual", "min_longer", "min"}, small, across);
    ui::put(more_, 0, y + air, across);
  }

  const tessera::Plugin *plugin_;
  int w_ = 0, h_ = 0;
  bool tall_ = false;
  Way way_;
  BigWord hero_;
  lv_obj_t *start_{}, *end_{}, *name_{}, *time_{}, *more_{}, *place_{}, *why_{};
};

}  // namespace

tessera::Tile *route(const tessera::Plugin *plugin) { return new Route(plugin); }

}  // namespace esphome::recipes
