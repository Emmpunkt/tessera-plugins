#pragma once
// A mask whose colour is another one at every height: pen.h's Mask runs from one colour to a second, and a tomato that ripens
// goes over green, yellow, orange and red, from its foot up. The pixels are a Mask's, so they count for the memory of all.
#include "pen.h"

namespace esphome::pomodoro {

class Bands {
 public:
  ~Bands() { drop(); }
  // `bands`: in how many strips the colour changes from the top to the foot. Null when there is no memory for it.
  uint8_t *open(int w, int h, int bands) {
    drop();
    pixels_ = mask_.open(w, h);
    if (pixels_) band_.resize(std::clamp(h / 2, 1, bands));
    return pixels_;
  }
  void drop() {
    if (!pixels_) return;
    for (auto &b : band_) lv_image_cache_drop(&b);
    mask_.drop();
    pixels_ = nullptr;
  }
  // `ink(at)`: the colour at a height, 0 at the top and 1 at the foot; it climbs or falls, so where both ends have one colour
  // the whole picture has it, and is painted in one piece.
  template <class Ink> void draw(const Pen &pen, int x, int y, Ink ink) {
    if (lv_color_eq(ink(0.0f), ink(1.0f))) return mask_.draw(pen, x, y, ink(0.0f));
    const int bands = pixels_ ? int(band_.size()) : 0, w = mask_.width(), h = mask_.height();
    const lv_area_t &clip = pen.layer->_clip_area;  // the glass is painted in parts: only what lies in this one
    for (int i = 0; i < bands; ++i) {
      const int from = h * i / bands, to = h * (i + 1) / bands;
      const lv_area_t a = {pen.ox + x, pen.oy + y + from, pen.ox + x + w - 1, pen.oy + y + to - 1};
      if (a.y1 > clip.y2 || a.y2 < clip.y1) continue;
      lv_image_dsc_t &m = band_[i];
      m = {};
      m.header.magic = LV_IMAGE_HEADER_MAGIC;
      m.header.cf = LV_COLOR_FORMAT_A8;
      m.header.w = m.header.stride = w;
      m.header.h = to - from;
      m.data = pixels_ + size_t(w) * from;
      m.data_size = uint32_t(w) * (to - from);
      lv_draw_image_dsc_t d;
      lv_draw_image_dsc_init(&d);
      d.src = &m;
      d.recolor = ink((i + 0.5f) / bands);
      d.recolor_opa = LV_OPA_COVER;
      lv_draw_image(pen.layer, &d, &a);
    }
  }

 private:
  Mask mask_;
  uint8_t *pixels_ = nullptr;
  tessera::List<lv_image_dsc_t> band_;
};

}  // namespace esphome::pomodoro
