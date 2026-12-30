#pragma once
// The plant in its pot, painted: the lily of lily.h as a mask of its leaves and one of each flower, and a pot that is as
// blue as its soil is wet. The pot is the one round thing here, lit from the left; the leaves are flat tones.
//
//   plant_.make(parent);
//   plant_.place(0, 0, w, h);             // the object: over the whole tile, so it may stand anywhere on it
//   plant_.grow(x, y, w, h, 0.62f);       // in this room, its pot on the foot, its soil 62 % wet
#include <memory>
#include "lily.h"
#include "pen.h"

namespace esphome::plant_mood {

class Plant : public Drawing {
 public:
  enum Side : uint8_t { MIDDLE, RIGHT };
  lv_color_t ground{};  // the card's own colour, which cannot be asked for while the glass is drawn

  // As large as it goes in this room, its pot on the foot. Worked out here and not in paint(): it takes a while.
  void grow(int x, int y, int w, int h, float wet, Side side = MIDDLE) {
    drop();
    droop_ = droop_at(wet);
    wet_ = wet;
    // A small one has fewer leaves, each broader: finer ones would only blur.
    const float about = std::min(w / 1.2f, float(h));
    few_ = about >= 100 ? 0 : about >= 58 ? 1 : 2;
    size(w, h);
    // It stands where the one that is well would stand: a glass of water does not move its pot.
    const Lily lily(droop_, few_, spread_, scale_ > 260);
    const Bounds well = Lily(0, few_, spread_).all(), now = lily.all();
    const float x1 = std::min(well.x1, now.x1), x2 = std::max(well.x2, now.x2);
    cx_ = x + w - int(std::ceil(x2 * scale_)) - (side == RIGHT ? 0 : std::max(0, int((w - (x2 - x1) * scale_) / 2)));
    foot_ = y + h;
    rim_ = foot_ - int(std::lround(Lily::POT_HIGH * scale_));
    if (!plain_) plain_ = !work(leaves_, false, lily.green(), [&](const Canvas &c) { lily.leaves(c); });
    for (int i = 0; i < Lily::BLOOMS; ++i) {
      if (!lily.has(i)) continue;
      if (!plain_) plain_ = !work(flower_[i], true, lily.white(i), [&](const Canvas &c) { lily.flower(c, i); });
      spike_[i] = lily.spike(i);
    }
    again();
  }
  // Gives the memory of its pictures back, for a large word that is worked out before it grows again.
  void drop() {
    leaves_.drop();
    for (Layer &f : flower_) f.drop();
  }

 protected:
  void paint(const Pen &pen) override {
    const bool dark = lv_color_luminance(ui::color(theme::CARD)) < 128;
    const lv_color_t white = ui::color(theme::KNOB), shade = ui::color(theme::SCRIM), yellow = ui::hue(Hue::YELLOW);
    pot(pen, white, lv_color_mix(ui::hue(Hue::BLUE), white, 200), shade);
    // Green, and the more it hangs the more it goes to the brown of a dry leaf.
    const lv_color_t fresh = dark ? ui::hue(Hue::GREEN) : lv_color_mix(shade, ui::hue(Hue::GREEN), 88);
    const lv_color_t leaf = lv_color_mix(lv_color_mix(yellow, shade, dark ? 220 : 168), fresh, lv_opa_t(150 * droop_));
    const Lily lily(droop_, plain_ ? std::max(few_, 1) : few_, spread_);
    if (plain_) {
      lily.strokes([&](float x1, float y1, float x2, float y2, float wide, float tone) {
        stroke(pen, x1, y1, x2, y2, wide, tone > 1 ? white : lv_color_mix(leaf, ground, lv_opa_t(255 * tone)));
      });
    } else {
      leaves_.draw(pen, leaf);
      for (Layer &f : flower_) f.draw(pen, white);
    }
    for (int i = 0; i < Lily::BLOOMS; ++i) {
      if (!lily.has(i)) continue;
      const Lily::Line &s = spike_[i];
      stroke(pen, s.x1, s.y1, s.x2, s.y2, few_ > 1 ? 0.045f : 0.03f, yellow, 2);
    }
  }

 private:
  // It holds up until its soil is dry, and then it goes in a day or two.
  static float droop_at(float wet) {
    const float t = std::clamp((0.30f - wet) / 0.20f, 0.0f, 1.0f);
    return t * t * (3 - 2 * t);
  }

  // Its size, and how far its leaves lean out: in a narrow room a plant that holds them closer is the larger one, in a low
  // room one that spreads them and holds its flower lower. So try a few.
  void size(int w, int h) {
    scale_ = 0;
    for (float spread : {1.3f, 1.06f, 0.88f, 0.74f, 0.62f, 0.5f}) {
      const Bounds well = Lily(0, few_, spread).all(2), now = droop_ > 0 ? Lily(droop_, few_, spread).all(2) : well;
      const float s = std::min((w - 2) / (std::max(well.x2, now.x2) - std::min(well.x1, now.x1)), (h - 1) / (well.high + Lily::POT_HIGH));
      if (s > scale_ * 1.015f) scale_ = s, spread_ = spread;
    }
    plain_ = false;
    if (ui::pictures()) return;
    // A board without PSRAM has 16 KB for all masks of a plugin. The leaves take three quarters of it at most, which leaves
    // the word some; where that would make another plant of it, it keeps its size and is drawn in plain strokes instead.
    const Bounds g = Lily(droop_, few_, spread_).green();
    const float most = std::sqrt(Mask::most() * 0.73f / ((g.x2 - g.x1) * (g.high - g.low)));
    plain_ = most < scale_ * 0.78f;
    if (!plain_) scale_ = std::min(scale_, most);
  }

  // One part in one ink, and where it lies: a mask, or strips for a flat part on a board that keeps its masks for the leaves.
  struct Layer {
    Mask mask;
    Strips strips;
    int x = 0, y = 0;
    void draw(const Pen &pen, lv_color_t c) { mask.draw(pen, x, y, c), strips.draw(pen, x, y, c); }
    void drop() { mask.drop(), strips.fill(0, 0, [](float, float) { return 0.0f; }); }
  };
  // draw(canvas) in a picture as large as these bounds. False when there is no memory for it.
  template <class Draw> bool work(Layer &to, bool flat, const Bounds &b, Draw draw) {
    const int x1 = int(std::floor(b.x1 * scale_)) - 1, x2 = int(std::ceil(b.x2 * scale_)) + 1;
    const int y1 = int(std::floor(-b.high * scale_)) - 1, y2 = int(std::ceil(-b.low * scale_)) + 1, w = x2 - x1, h = y2 - y1;
    std::unique_ptr<uint8_t, void (*)(void *)> scratch(nullptr, roomy::release);
    const bool strips = flat && !ui::pictures();
    if (strips) scratch.reset(static_cast<uint8_t *>(roomy::allocate(size_t(w) * h)));
    uint8_t *pixels = strips ? scratch.get() : to.mask.open(w, h);
    if (!pixels) return false;
    std::fill_n(pixels, size_t(w) * h, uint8_t(0));
    tessera::List<float> row(w + 2);
    draw(Canvas{pixels, w, h, scale_, float(-x1), float(-y1), row.data()});
    if (strips) to.strips.fill(w, h, [&](float x, float y) { return pixels[size_t(y) * w + size_t(x)] / 255.0f; });
    to.x = cx_ + x1, to.y = rim_ + y1;
    return true;
  }

  // A line of the plant's own units on the glass.
  void stroke(const Pen &pen, float x1, float y1, float x2, float y2, float wide, lv_color_t c, int least = 1) const {
    pen.line(cx_ + x1 * scale_, rim_ - y1 * scale_, cx_ + x2 * scale_, rim_ - y2 * scale_, std::max(least, int(std::lround(wide * scale_))), c);
  }

  // White to where the soil is wet, blue under that. Two pieces of the same pot, so both have its round corners and its light.
  void pot(const Pen &pen, lv_color_t white, lv_color_t water, lv_color_t shade) const {
    const int high = foot_ - rim_, level = foot_ - int(std::lround(high * 0.94f * wet_)), middle = rim_ + high / 2;
    const int lip = std::max(1, int(scale_ * 0.014f)), corner = std::max(2, int(scale_ * 0.055f));
    const auto part = [&](int from, int to, lv_color_t c) {
      piece(pen, from, std::min(to, middle), lip, c, shade);
      piece(pen, std::max(from, middle), to, corner, c, shade);
    };
    part(rim_, level, white);
    part(level, foot_, water);
  }
  // The rows from..to of a pot with these corners: all of it is drawn, and the clip lets only those through.
  void piece(const Pen &pen, int from, int to, int radius, lv_color_t c, lv_color_t shade) const {
    if (to <= from) return;
    const int wide = int(std::lround(Lily::POT_WIDE * scale_)) & ~1, x = pen.ox + cx_ - wide / 2;
    const lv_area_t held = pen.layer->_clip_area, rows = {x, pen.oy + from, x + wide - 1, pen.oy + to - 1};
    if (lv_area_intersect(&pen.layer->_clip_area, &held, &rows)) {
      lv_draw_rect_dsc_t d;
      lv_draw_rect_dsc_init(&d);
      d.radius = radius;
      d.bg_grad.dir = LV_GRAD_DIR_HOR;
      d.bg_grad.stops_count = 2;
      d.bg_grad.stops[0] = {c, LV_OPA_COVER, 60};
      d.bg_grad.stops[1] = {lv_color_mix(shade, c, 42), LV_OPA_COVER, 255};
      const lv_area_t whole = {rows.x1, pen.oy + rim_, rows.x2, pen.oy + foot_ - 1};
      lv_draw_rect(pen.layer, &d, &whole);
    }
    pen.layer->_clip_area = held;
  }

  float droop_ = 0, wet_ = 0, scale_ = 1, spread_ = 1;
  int few_ = 0, cx_ = 0, rim_ = 0, foot_ = 0;  // cx_, rim_: where the plant's own 0, 0 lies
  bool plain_ = false;
  Layer leaves_, flower_[Lily::BLOOMS];
  Lily::Line spike_[Lily::BLOOMS]{};
};

}  // namespace esphome::plant_mood
