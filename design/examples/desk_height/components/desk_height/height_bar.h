#pragma once
// The desk's way as a standing bar: filled to where the top is, soft on to where it goes, a notch at each of the two heights
// somebody works at. The grip is the one part with depth, because it is the one part a finger takes hold of.
#include "pen.h"

namespace esphome::desk_height {

// Draws only inside this part of the drawing.
struct Clip {
  Clip(const Pen &pen, int x, int y, int w, int h) : layer(pen.layer), was(pen.layer->_clip_area) {
    lv_area_t &c = layer->_clip_area;
    c.x1 = std::max<int32_t>(c.x1, pen.ox + x), c.y1 = std::max<int32_t>(c.y1, pen.oy + y);
    c.x2 = std::min<int32_t>(c.x2, pen.ox + x + w - 1), c.y2 = std::min<int32_t>(c.y2, pen.oy + y + h - 1);
    any = c.x1 <= c.x2 && c.y1 <= c.y2;
  }
  ~Clip() { layer->_clip_area = was; }
  lv_layer_t *layer;
  lv_area_t was;
  bool any;
};

class HeightBar : public Drawing {
 public:
  static int wide() { return ui::mm(8); }  // of the grip, and so of the whole
  void lay(int x, int y, int h) {
    h_ = h;
    place(x - AIR(), y - AIR(), wide() + 2 * AIR(), h + 2 * AIR());
    again();
  }
  void range(float low, float high) {
    if (low == low_ && high == high_) return;
    low_ = low, high_ = high;
    again();
  }
  // `at`: the real height, NAN when nobody knows. `to`: where the grip stands.
  void set(float at, float to, float sit, float stand) {
    if ((at == at_ || (std::isnan(at) && std::isnan(at_))) && to == to_ && sit == sit_ && stand == stand_) return;
    at_ = at, to_ = to, sit_ = sit, stand_ = stand;
    again();
  }
  void there(bool there) { ui::show(obj_, there); }
  float px() const { return (h_ - high()) / (high_ - low_); }                            // pixels to the centimetre
  float at(int y) const { return std::clamp(high_ - (y - high() / 2) / px(), low_, high_); }  // the height at this place

 protected:
  static int AIR() { return ui::px(4); }
  static int high() { return ui::mm(4); }  // of the grip
  float y_of(float cm) const { return AIR() + high() / 2.0f + (high_ - std::clamp(cm, low_, high_)) * px(); }
  void paint(const Pen &pen) override {
    const lv_color_t track = ui::color(theme::TRACK), on = ui::color(theme::ACCENT);
    const int w = ui::mm(4), x = AIR() + (wide() - w) / 2, foot = AIR() + h_;
    pen.rect(x, AIR(), w, h_, w / 2, track);
    if (std::isfinite(at_)) {
      const auto fill = [&](float y, lv_color_t c) {
        const Clip part(pen, x, int(std::lround(y)), w, foot);  // the whole bar, cut off straight at the reading
        if (part.any) pen.rect(x, AIR(), w, h_, w / 2, c);
      };
      if (to_ > at_) fill(y_of(to_), lv_color_mix(on, track, 90));
      fill(y_of(at_), to_ < at_ ? lv_color_mix(on, track, 90) : on);
      if (to_ < at_) fill(y_of(to_), on);
    }
    for (const float mark : {sit_, stand_}) pen.rect(x, y_of(mark) - ui::px(1), w, std::max(2, ui::px(3)), 0, ui::color(theme::CARD));
    if (!std::isfinite(to_)) return;
    const int h = high(), y = int(y_of(to_)) - h / 2, line = std::max(1, ui::px(2));
    pen.rect(AIR() - 1, y + ui::px(2), wide() + 2, h, h / 2, lv_color_black(), 70);
    pen.rect(AIR(), y, wide(), h, h / 2, lv_color_white());
    pen.rect(AIR() + wide() / 4, y + (h - line) / 2.0f, wide() - wide() / 4 * 2, line, 0, ui::pigment(Hue::GREY));
  }

 private:
  int h_ = 0;
  float low_ = 62, high_ = 127, at_ = NAN, to_ = NAN, sit_ = 72, stand_ = 112;
};

}  // namespace esphome::desk_height
