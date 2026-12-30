#pragma once
// The fruits as pictures: a tomato that is as ripe as its session is far, and the slice of it that a break eats.
#include "bands.h"
#include "fruit.h"
#include "pen.h"

namespace esphome::pomodoro {

// The masks of one tomato. Fruits of the same size on a screen share them: the four of a vine, and two tiles.
class Picture {
 public:
  struct Box { int x = 0, y = 0, w = 0, h = 0; };
  static int height(int size) { return int(std::ceil((TOP + BELLY) * size / 2.0f)); }
  // Null when there is no memory for it now.
  static Picture *of(int size) {
    for (Picture *p = all_; p; p = p->next_)
      if (p->size_ == size) return ++p->users_, p;
    auto *p = new Picture(size);
    if (p->work_out()) return p;
    delete p;
    return nullptr;
  }
  void let_go() {
    if (!--users_) delete this;
  }
  Box body_box, leaf_box, gloss_box;
  Bands body, lit;
  Mask gloss, leaf, leaf_lit;

 private:
  explicit Picture(int size) : size_(size), next_(all_) { all_ = this; }
  ~Picture() {
    Picture **p = &all_;
    while (*p != this) p = &(*p)->next_;
    *p = next_;
  }
  Box box(float x1, float y1, float x2, float y2) const {
    const float r = size_ / 2.0f;
    const int x = std::max(0, int((x1 + 1) * r)), y = std::max(0, int((y1 + TOP) * r));
    return {x, y, std::min(size_, int(std::ceil((x2 + 1) * r))) - x, std::min(height(size_), int(std::ceil((y2 + TOP) * r))) - y};
  }
  bool work_out() {
    body_box = box(-1, -0.83f, 1, BELLY + 0.01f), leaf_box = box(-0.70f, -TOP, 0.60f, -0.05f), gloss_box = box(-0.86f, -0.69f, 0.17f, 0.22f);
    if (2 * body_box.w * body_box.h + 2 * leaf_box.w * leaf_box.h + gloss_box.w * gloss_box.h > Mask::left()) return false;
    const int bands = ui::pictures() ? 64 : 24, step = std::clamp(size_ / 90, 1, 3);
    struct Sheet { const Box &box; uint8_t *to; };  // in the order of `ink` below
    const Sheet sheets[] = {{body_box, body.open(body_box.w, body_box.h, bands)}, {body_box, lit.open(body_box.w, body_box.h, bands)},
                            {leaf_box, leaf.open(leaf_box.w, leaf_box.h)}, {leaf_box, leaf_lit.open(leaf_box.w, leaf_box.h)},
                            {gloss_box, gloss.open(gloss_box.w, gloss_box.h)}};
    for (const auto &s : sheets)
      if (!s.to) return false;
    const float r = size_ / 2.0f;
    tessera::List<Relief> room(grid_room(size_, step));
    over_grid<Relief>(size_, height(size_), step, room.data(), [&](int x, int y) { return relief((x + 0.5f) / r - 1, (y + 0.5f) / r - TOP); },
                      [&](int x, int y, const Relief &at) {
      const Tomato t = tomato_from(at, (x + 0.5f) / r - 1, (y + 0.5f) / r - TOP, 1 / r);
      const float ink[] = {t.body, t.lit, t.leaf, t.leaf_lit, t.gloss};
      for (int i = 0; i < 5; ++i) {
        const Sheet &s = sheets[i];
        if (x >= s.box.x && y >= s.box.y && x < s.box.x + s.box.w && y < s.box.y + s.box.h)
          s.to[size_t(y - s.box.y) * s.box.w + x - s.box.x] = uint8_t(ink[i] * 255 + 0.5f);
      }
    });
    return true;
  }
  static inline Picture *all_ = nullptr;
  int size_, users_ = 1;
  Picture *next_;
};

// One tomato of `size` pixels across; it may be drawn several times, each as ripe as it is.
class WholeFruit {
 public:
  WholeFruit() = default;
  WholeFruit(const WholeFruit &) = delete;
  WholeFruit &operator=(const WholeFruit &) = delete;
  ~WholeFruit() { drop(); }
  // How high a tomato is with its stem, and how wide the widest is that stands in a height.
  static int height(int size) { return Picture::height(size); }
  static int across(int high) { return int(high * 2 / (TOP + BELLY)); }
  // A board without PSRAM has 16 KB for all its masks: one of this size.
  static int most() { return ui::pictures() ? 700 : 78; }
  int size() const { return size_; }

  void make(int size) {
    size = std::min(size, most());
    if (size == size_ && picture_) return;
    drop();
    size_ = size;
    if (size >= 4) picture_ = Picture::of(size);
  }
  void drop() {
    if (picture_) picture_->let_go();
    picture_ = nullptr;
    size_ = 0;
  }
  // `ripe`: how far, 0 green to 1 red. It starts at the foot and climbs, as it does on the plant.
  void draw(const Pen &pen, int x, int y, float ripe) const {
    if (size_ < 4) return;
    if (!picture_) return plain(pen, x, y, ripe);
    Picture &p = *picture_;
    const int bx = x + p.body_box.x, by = y + p.body_box.y, lx = x + p.leaf_box.x, ly = y + p.leaf_box.y;
    const auto at = [ripe](float v) { return skin((ripe * (1 + CLIMB) - (1 - v)) / CLIMB); };
    p.body.draw(pen, bx, by, [&](float v) { return shade(at(v)); });
    p.lit.draw(pen, bx, by, at);
    p.gloss.draw(pen, x + p.gloss_box.x, y + p.gloss_box.y, ui::color(theme::INSTRUMENT_INK));
    p.leaf.draw(pen, lx, ly, shade(ui::pigment(Hue::GREEN)));
    p.leaf_lit.draw(pen, lx, ly, lv_color_mix(ui::pigment(Hue::YELLOW), ui::pigment(Hue::GREEN), 46));
  }
  // Its colours from green over yellow and orange to red.
  static lv_color_t skin(float ripe) {
    const lv_color_t red = lv_color_mix(ui::pigment(Hue::ORANGE), ui::pigment(Hue::RED), 40);
    const lv_color_t turning = lv_color_mix(ui::pigment(Hue::ORANGE), ui::pigment(Hue::YELLOW), 140);
    const lv_color_t green = lv_color_mix(ui::pigment(Hue::YELLOW), ui::pigment(Hue::GREEN), 76);
    ripe = unit(ripe);
    return ripe < TURN ? lv_color_mix(turning, green, uint8_t(255 * ripe / TURN)) : lv_color_mix(red, turning, uint8_t(255 * (ripe - TURN) / (1 - TURN)));
  }
  static lv_color_t shade(lv_color_t c) { return lv_color_darken(c, 158); }

 private:
  // Without memory for the picture: a disc with a crown of five strokes, in the same place and as ripe.
  void plain(const Pen &pen, int x, int y, float ripe) const {
    const int across = size_ * 88 / 100, thick = std::max(2, size_ / 11);
    const float cx = x + size_ / 2.0f, cy = y + height(size_) - across * 0.86f;
    const lv_color_t deep = ui::pigment(Hue::GREEN), green = lv_color_mix(deep, shade(deep), 90);
    pen.disc(cx, y + height(size_) - across / 2.0f, across, skin(ripe));
    pen.disc(x + size_ * 0.30f, y + height(size_) - across * 0.55f, std::max(2, size_ / 9), ui::color(theme::INSTRUMENT_INK), 200);
    for (int i = 0; i < 5; ++i) pen.line(cx, cy, cx + size_ * 0.25f * std::cos(i * 0.785f), cy + size_ * 0.16f * std::sin(i * 0.785f), thick, green);
    pen.line(cx, cy, cx + size_ * 0.04f, y + thick, thick, green);
  }
  static constexpr float CLIMB = 0.8f;  // how much of its height is on its way from green to red
  static constexpr float TURN = 0.45f;
  int size_ = 0;
  Picture *picture_ = nullptr;
};

// The slice: five chambers, and each fifth of the break one of them is eaten.
class CutFruit {
 public:
  int size() const { return size_; }
  void make(int size) {
    if (size == size_ && gel_.made()) return;
    drop();
    size_ = size;
    const int step = std::clamp(size / 90, 1, 3);
    tessera::List<Cut> room(grid_room(size, step));
    uint8_t *gel = 2 * size * size <= Mask::left() ? gel_.open(size, size) : nullptr, *pale = gel ? pale_.open(size, size) : nullptr;
    if (!pale) return gel_.drop();
    const float r = size / 2.0f;
    over_grid<Cut>(size, size, step, room.data(), [&](int x, int y) { return cut((x + 0.5f) / r - 1, (y + 0.5f) / r - 1); },
                   [&](int, int, const Cut &at) {
      const Slice s = slice_from(at, 1 / r);
      *gel++ = uint8_t(s.gel * 255 + 0.5f);
      *pale++ = uint8_t(s.pale * 255 + 0.5f);
    });
  }
  void drop() {
    gel_.drop();
    pale_.drop();
    size_ = 0;
  }
  // `left`: the chambers still there, 0 to 5. `ground`: what it lies on.
  void draw(const Pen &pen, int x, int y, int left, lv_color_t ground) {
    if (size_ < 4) return;
    const lv_color_t red = WholeFruit::skin(1), light = ui::color(theme::INSTRUMENT_INK);
    const int rind = std::max(1, int(size_ * 0.028f + 0.5f));
    const float cx = x + size_ / 2.0f, cy = y + size_ / 2.0f;
    pen.disc(cx, cy, size_, red);
    pen.disc(cx, cy, size_ - 2 * rind, lv_color_mix(light, red, 100));
    const lv_color_t gel = lv_color_darken(lv_color_mix(ui::pigment(Hue::ORANGE), red, 30), 30), pale = lv_color_mix(ui::pigment(Hue::YELLOW), light, 115);
    if (gel_.made()) gel_.draw(pen, x, y, gel), pale_.draw(pen, x, y, pale);
    else plain(pen, cx, cy, gel, pale);
    eaten(pen, x + size_ / 2, y + size_ / 2, size_ / 2 + 1, CHAMBERS - left, ground);
  }

 private:
  // The ground over the chambers that are gone, clockwise from twelve o'clock, with a little of them still to be seen.
  static void eaten(const Pen &pen, int cx, int cy, int r, int chambers, lv_color_t ground) {
    constexpr lv_opa_t VEIL = 216;
    if (chambers <= 0) return;
    if (chambers >= CHAMBERS) return pen.disc(cx, cy, 2 * r, ground, VEIL);
    lv_draw_arc_dsc_t d;
    lv_draw_arc_dsc_init(&d);
    d.center = {pen.ox + cx, pen.oy + cy};
    d.radius = d.width = r;
    d.start_angle = 270;
    d.end_angle = (270 + 360 * chambers / CHAMBERS) % 360;
    d.color = ground;
    d.opa = VEIL;
    lv_draw_arc(pen.layer, &d);
  }
  // Without memory for the picture: a chamber is two thick strokes in a V, with three seeds in it.
  void plain(const Pen &pen, float cx, float cy, lv_color_t gel, lv_color_t pale) const {
    const float r = size_ / 2.0f, part = 6.2831853f / CHAMBERS;
    const auto stroke = [&](float a1, float r1, float a2, float r2, float thick, lv_color_t c) {
      pen.line(cx + r * r1 * std::sin(a1), cy - r * r1 * std::cos(a1), cx + r * r2 * std::sin(a2), cy - r * r2 * std::cos(a2), std::max(1, int(r * thick + 0.5f)), c);
    };
    for (int i = 0; i < CHAMBERS; ++i) {
      const float a = (i + 0.5f) * part;
      for (float to : {-0.27f, 0.0f, 0.27f}) stroke(a, 0.42f, a + to, 0.68f, 0.28f, gel);
      for (float to : {-0.27f, 0.0f, 0.27f}) stroke(a + to, 0.60f, a + to, 0.68f, 0.07f, pale);
    }
  }
  int size_ = 0;
  Mask gel_, pale_;
};

}  // namespace esphome::pomodoro
