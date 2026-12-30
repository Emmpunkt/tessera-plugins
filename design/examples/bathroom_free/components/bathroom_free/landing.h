#pragma once
// The landing with the bathroom's door at its end, over the whole card. Open: its light falls over the floor and runs off the card.
// Shut: a line of light under it, a little of it on the floor, and two feet in it. All flat: two tones for the landing, one for the
// light, one for the door. The numbers are places on the card, its margin included.
#include "cat.h"
#include "pen.h"

namespace esphome::bathroom_free {

class Landing : public Drawing {
 public:
  Card card;
  int floor = 0, door = 0, top = 0;  // where the floor starts, how wide the door is, and its top
  bool open = false;
  bool whole = false;                // the door is there up to its top; else the card's edge cuts it off

  static lv_color_t light() { return lv_color_mix(ui::pigment(Hue::YELLOW), ui::color(theme::PRESET_INK_LIGHT), 100); }
  static lv_color_t wall() { return lv_color_mix(ui::pigment(Hue::TEAL), ui::color(theme::INSTRUMENT), 42); }
  static lv_color_t boards() { return lv_color_mix(ui::pigment(Hue::TEAL), ui::color(theme::INSTRUMENT), 68); }

  // How wide the light is on a line of the floor, also past the card's edge: what lies in it is fitted with this.
  int lit(int y) const { return door + (card.w - door) * (y - floor) / std::max(1, leaves() - floor); }
  // How far the light under the shut door comes over the floor.
  int spill() const { return std::max(ui::px(4), std::min(door * 12 / 100, card.h * 8 / 100)); }
  // Worked out once for a size; 0: no cat.
  void seat_cat(int high) {
    if (high == cat_high_) return;
    cat_high_ = high;
    if (high) cat_.fill(high * 80 / 100, high, [high](float x, float y) { return cat(x, y, high); });
  }

 protected:
  void paint(const Pen &pen) override {
    band(pen, 0, floor, wall());
    band(pen, floor, card.h, boards());
    if (open) opened(pen);
    else shut(pen);
  }

 private:
  // The light reaches the card's sides over its round corners, so the corners are all light.
  int leaves() const { return card.h - card.corner; }
  int left() const { return (card.w - door) / 2; }
  int right() const { return left() + door; }

  void opened(const Pen &pen) const {
    const lv_color_t lamp = light();
    band(pen, leaves(), card.h, lamp);
    fan(pen, floor, leaves(), left(), lamp);
    pen.rect(left(), top, door, floor - top, 0, lamp);
    if (!whole) return;
    // The door opens towards you, so its near edge is higher and lower than its frame.
    const int near = left() - door * 40 / 100, more = door * 9 / 100;
    pen.rect(near, top, left() - near, floor - top, 0, leaf());
    triangle(pen, {near, top - more}, {near, top}, {left(), top}, leaf());
    triangle(pen, {near, floor + more}, {near, floor}, {left(), floor}, leaf());
    knob(pen, left() - door * 31 / 100);
  }
  void shut(const Pen &pen) {
    const int slit = std::max(ui::px(4), std::min(ui::mm(2), door * 6 / 100)), out = spill(), foot = std::max(3, door * 13 / 100);
    pen.rect(left(), top, door, floor - top, 0, leaf());
    if (whole) knob(pen, right() - door * 15 / 100);
    fan(pen, floor, floor + out, out * 9 / 10, lv_color_mix(light(), boards(), 120));
    pen.rect(left(), floor - slit, door, slit, 0, light());
    // The feet make room for the cat.
    for (int at : {cat_high_ ? 60 : 36, cat_high_ ? 84 : 64}) pen.rect(left() + door * at / 100 - foot / 2, floor - slit, foot, slit + out, 0, boards());
    if (cat_high_) cat_.draw(pen, left() + door * 22 / 100 - cat_high_ * 34 / 100, floor + out / 2 - cat_high_, night());
  }
  static lv_color_t leaf() {
    return lv_color_mix(lv_color_mix(ui::pigment(Hue::RED), ui::pigment(Hue::ORANGE), 150), ui::color(theme::INSTRUMENT), 200);
  }
  static lv_color_t night() { return lv_color_mix(ui::color(theme::INSTRUMENT), lv_color_darken(boards(), 255), 150); }
  void knob(const Pen &pen, int x) const { pen.disc(x, top + (floor - top) * 54 / 100, std::max(ui::px(4), door * 9 / 100) | 1, light()); }

  // Light on the floor from the door's width at `from` to `wider` more at each side at `to`.
  void fan(const Pen &pen, int from, int to, int wider, lv_color_t c) const {
    pen.rect(left(), from, door, to - from, 0, c);
    triangle(pen, {left(), from}, {left(), to}, {left() - wider, to}, c);
    triangle(pen, {right() - 1, from}, {right() - 1, to}, {right() - 1 + wider, to}, c);
  }
  // The card between two heights in one colour, with the card's own round corners: a rounded card of which only this part is painted.
  void band(const Pen &pen, int from, int to, lv_color_t c) const {
    const lv_area_t clip = pen.layer->_clip_area;
    lv_area_t part = clip;
    part.y1 = std::max<int32_t>(clip.y1, pen.oy + from), part.y2 = std::min<int32_t>(clip.y2, pen.oy + to - 1);
    if (part.y1 > part.y2) return;
    pen.layer->_clip_area = part;
    pen.rect(0, 0, card.w, card.h, card.corner, c);
    pen.layer->_clip_area = clip;
  }
  static void triangle(const Pen &pen, tessera::Point a, tessera::Point b, tessera::Point c, lv_color_t colour) {
    lv_draw_triangle_dsc_t d;
    lv_draw_triangle_dsc_init(&d);
    int i = 0;
    for (const auto &p : {a, b, c}) d.p[i].x = pen.ox + p.x, d.p[i++].y = pen.oy + p.y;
    d.color = colour;
    lv_draw_triangle(pen.layer, &d);
  }
  int cat_high_ = 0;
  Strips cat_;
};

}  // namespace esphome::bathroom_free
