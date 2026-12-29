// A reading on a scale everybody knows: UV, pollen, a battery, a tank.
//
//   lowest     a cell of a 2.8-inch screen: the number as high as the tile, its word and the scale beside it
//   flat       the name, the number with its word, the scale on the foot; with the width, what to do about it at the right
//   tall       a ring with the reading in it; lying down, the words beside it; standing with room, over it
#include "recipes.h"

namespace esphome::recipes {

using tessera::Font;
using tessera::Hue;
namespace ui = tessera::ui;

class Gauge : public tessera::Tile {
 public:
  explicit Gauge(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width;
    h_ = c.height;
    tall_ = h_ >= ui::mm(24);
    if (tall_) ring_ = ui::ring(c.parent, Hue::ORANGE);
    else scale_ = ui::level(c.parent, Hue::ORANGE);
    name_ = ui::label(c.parent, tall_ ? Font::TITLE : Font::BODY, tall_ ? theme::INK : theme::MUTED);
    number_ = ui::value(tall_ ? ring_ : c.parent, Font::VALUE);
    word_ = ui::label(c.parent, tall_ ? Font::BODY_LARGE : Font::TITLE, tall_ ? theme::MUTED : theme::INK);
    low_ = h_ < ui::mm(10);
    if (!tall_ && !low_ && w_ >= ui::mm(40)) advice_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    over_ = tall_ && h_ - w_ * 885 / 1000 >= ui::mm(22);
    if (tall_ && (over_ || w_ > h_ * 14 / 10)) advice_ = ui::text(c.parent, Font::BODY_LARGE, theme::MUTED);
  }

  void on_state(JsonObjectConst) override {
    const std::string reading = "6";
    const float share = 6 / 11.0f;
    ui::set_text(name_, "UV index");
    ui::set_text(word_, "High");
    if (low_) return low(reading, share);
    if (!tall_) return flat(reading, share);
    ui::set_ring(ring_, share);
    const bool beside = advice_ && !over_;
    const int top = beside ? 0 : ui::cap_height(Font::TITLE) + ui::mm(3);
    const int side = std::min(beside ? w_ / 2 : w_, (h_ - top) * 113 / 100);
    lv_obj_set_size(ring_, side, side * 885 / 1000);
    lv_obj_set_pos(ring_, beside ? 0 : (w_ - side) / 2, beside ? (h_ - side * 885 / 1000) / 2 : h_ - side * 885 / 1000);
    const Font face = ui::fit(reading, side / 2, side * 34 / 100);
    ui::set_value_font(number_, face);
    ui::set_value(number_, reading);
    // The number on the circle's own middle, the word where the ring is open.
    lv_obj_set_pos(number_, (side - ui::value_width(reading, "", face)) / 2, (side - ui::cap_height(face)) / 2);
    if (over_) {
      // The ring keeps the foot and the full width; what it means has the room over it.
      ui::set_font(word_, ui::fit("High", w_, ui::mm(9)));
      ui::set_color(word_, theme::INK);
      ui::set_text(advice_, "Cover up until 16:00");
      int y = ui::put(name_, 0, 0, w_);
      ui::set_color(name_, theme::MUTED);
      y = ui::put(word_, 0, y + ui::mm(3), w_);
      ui::put(advice_, 0, y + ui::mm(2) + ui::px(3), w_);
    } else if (beside) {
      const int x = side + ui::mm(5), wide = w_ - x;
      ui::set_text(advice_, "Cover up\nuntil 16:00");  // broken here: LVGL would break the time at its colon
      const int lines = 2 * ui::line_height(Font::BODY_LARGE);
      lv_obj_set_size(advice_, wide, lines);
      const int block = ui::cap_height(Font::TITLE) + ui::mm(3) + ui::cap_height(Font::HEADLINE) + ui::mm(2) + lines;
      ui::set_font(word_, Font::HEADLINE);
      ui::set_color(word_, theme::INK);
      int y = ui::put(name_, x, (h_ - block) / 2, wide);
      ui::set_color(name_, theme::MUTED);
      y = ui::put(word_, x, y + ui::mm(2), wide);
      lv_obj_set_pos(advice_, x, y + ui::mm(2));
    } else {
      ui::put(name_, 0, 0, w_);
      const int wide = ui::text_width("High", Font::BODY_LARGE);
      ui::put(word_, (w_ - wide) / 2, -1);
    }
  }

 private:
  // The number fills the height, so it is still the hero on 37 pixels; its word says what it is a number of.
  void low(const std::string &reading, float share) {
    const Font face = ui::fit(reading, w_ / 3, h_);
    ui::set_value_font(number_, face);
    ui::set_value(number_, reading);
    ui::put(number_, 0, (h_ - ui::cap_height(face)) / 2);
    const int x = ui::value_width(reading, "", face) + ui::mm(2), thick = ui::px(8);
    const int block = ui::cap_height(Font::TITLE) + ui::mm(1) + ui::px(3) + thick;
    ui::show(name_, false);
    ui::set_text(word_, "High UV");
    const int y = ui::put(word_, x, (h_ - block) / 2, w_ - x);
    lv_obj_set_size(scale_, w_ - x, thick);
    lv_obj_set_pos(scale_, x, y + ui::mm(1) + ui::px(3));
    ui::set_level(scale_, share, {.scale = tessera::Scale::GOOD_TO_BAD});
  }

  void flat(const std::string &reading, float share) {
    const int thick = ui::mm(2), gap = ui::mm(1) + ui::px(3);
    const int top = ui::put(name_, 0, 0, w_) + gap, foot = h_ - thick - gap;
    const Font face = ui::fit(reading, w_ / 2, foot - top);
    ui::set_value_font(number_, face);
    ui::set_value(number_, reading);
    ui::put(number_, 0, foot - ui::cap_height(face));
    ui::put(word_, ui::value_width(reading, "", face) + ui::mm(1) + ui::px(3), foot - ui::cap_height(Font::TITLE));
    if (advice_) {  // what to do about it, on the number's foot at the right edge
      ui::set_text(advice_, "Cover up until 16:00");
      ui::put(advice_, w_ - ui::text_width("Cover up until 16:00", Font::BODY), foot - ui::cap_height(Font::BODY));
    }
    lv_obj_set_size(scale_, w_, thick);
    lv_obj_set_pos(scale_, 0, h_ - thick);
    ui::set_level(scale_, share, {.scale = tessera::Scale::GOOD_TO_BAD});
  }

  const tessera::Plugin *plugin_;
  int w_ = 0, h_ = 0;
  bool tall_ = false, low_ = false, over_ = false;
  lv_obj_t *ring_{}, *scale_{}, *name_{}, *number_{}, *word_{}, *advice_{};
};

tessera::Tile *gauge(const tessera::Plugin *plugin) { return new Gauge(plugin); }

}  // namespace esphome::recipes
