#pragma once
// One cup on the screen: china and coffee as plain discs, and over them two masks worked out once, the dark (every shadow and
// every bend of the china) and the milk. So a round, lit thing costs two pictures of one byte a pixel, in colours that are
// mixed when it is painted.
#include <algorithm>
#include <cmath>
#include "cup_shape.h"
#include "pen.h"

namespace esphome::coffee_count {

class Cup {
 public:
  // On a board without PSRAM a cup keeps to 16 KB for its two masks, which is this high, without its saucer.
  static int most() { return ui::pictures() ? 1200 : 104; }
  // How wide a cup of this height is, its ear and its shadow with it.
  static int width_of(int h) {
    const Size s = size(h);
    return s.left + s.right;
  }
  // The highest cup that is no wider than this.
  static int fitting(int w, int h) {
    h = std::min(h, most());
    while (h > 1 && width_of(h) > w) --h;
    return h;
  }
  // How far a point is from the edge of a cup of this height, from the cup's own corner; the ear left out.
  static float away(int h, float x, float y) {
    const Size s = size(h);
    return std::sqrt((x - s.left) * (x - s.left) + (y - s.top) * (y - s.top)) - s.r;
  }
  int width() const { return w_; }
  int height() const { return h_; }

  // A cup this high, with so many layers of milk; none is an empty cup. The same again costs nothing.
  void pour(int h, int layers) {
    h = std::min(h, most());
    if (h == h_ && layers == layers_) return;
    const Size s = size(h);
    saucer_ = on_saucer(h), layers_ = layers;
    r_ = s.r, cx_ = s.left, cy_ = s.top;
    w_ = s.left + s.right, h_ = h;
    unit_ = r_ / (saucer_ ? cup::SAUCER : 1.0f);
    pool_ = int(cup::POOL * unit_);
    const float pixel = 1 / unit_;
    milk_.drop();  // its memory back first: a small board has it once
    dark_.fill(w_, h_, [&](float x, float y) { return cup::shade((x - cx_) * pixel, (y - cy_) * pixel, saucer_, layers > 0, pixel); });
    if (!layers) return;
    // Only as large as the tulip, which leaves a border of coffee.
    const float own = 1 / (unit_ * cup::POOL);
    milk_x_ = -int(0.80f * pool_), milk_y_ = -int(0.88f * pool_);
    milk_.fill(-2 * milk_x_, int(0.96f * pool_) - milk_y_, [&](float x, float y) { return 0.97f * cup::foam((x + milk_x_) * own, (y + milk_y_) * own, layers, own); });
  }

  void draw(const Pen &pen, int x, int y) {
    const lv_color_t warm = ui::hue(Hue::ORANGE);
    const lv_color_t cream = lv_color_mix(warm, ui::color(theme::KNOB), 14), dark = lv_color_mix(warm, ui::color(theme::INSTRUMENT), 50),
                     coffee = lv_color_mix(warm, dark, 148);
    const int cx = x + cx_, cy = y + cy_;
    pen.disc(cx, cy, 2 * r_, cream);
    if (!saucer_) {
      const float from = cup::EAR_FROM * unit_, to = cup::EAR_TO * unit_;
      pen.line(cx + cup::EAR_X * from, cy + cup::EAR_Y * from, cx + cup::EAR_X * to, cy + cup::EAR_Y * to,
               std::max(2, int(lroundf(2 * cup::EAR * unit_))), cream);
    }
    if (layers_) pen.disc(cx, cy, 2 * pool_, coffee);
    else if (!dark_.made()) pen.disc(cx, cy, 2 * pool_, lv_color_mix(dark, cream, 40));  // no memory for its shades: a flat cup
    dark_.draw(pen, x, y, dark);
    if (layers_) milk_.draw(pen, cx + milk_x_, cy + milk_y_, cream);
  }

 private:
  struct Size { int r, left, right, top; };
  static bool on_saucer(int h) { return h >= ui::mm(21) && ui::pictures(); }
  // Whole pixels, so the discs and the masks have the same edges; around them room for the shadow, until that is gone.
  static Size size(int h) {
    h = std::min(h, most());
    const bool saucer = on_saucer(h);
    const float base = saucer ? cup::SAUCER : 1.0f;
    const int r = int((h - 1) * base / (2 * base + 0.25f));
    const float unit = r / base;
    return {r, r + int(std::ceil(unit * 0.07f)), int(std::ceil(unit * (saucer ? base + 0.18f : 1.29f))), r + int(std::ceil(unit * 0.04f))};
  }
  int w_ = 0, h_ = 0, r_ = 0, cx_ = 0, cy_ = 0, pool_ = 0, layers_ = -1, milk_x_ = 0, milk_y_ = 0;
  float unit_ = 1;
  bool saucer_ = false;
  Mask dark_, milk_;
};

}  // namespace esphome::coffee_count
