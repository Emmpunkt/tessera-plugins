// A reading on a scale everybody knows: UV, pollen, a battery, a tank. In a cell the reading and its word with the scale
// under them; with room a ring, the reading in it.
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
    if (tall_ && w_ > h_ * 14 / 10) advice_ = ui::text(c.parent, Font::BODY_LARGE, theme::MUTED);
  }

  void on_state(JsonObjectConst) override {
    const std::string reading = "6";
    const float share = 6 / 11.0f;
    ui::set_text(name_, "UV index");
    ui::set_text(word_, "High");
    if (!tall_) {
      const int thick = std::max(ui::px(10), ui::mm(2));
      ui::put(name_, 0, 0, w_);
      const Font face = ui::fit(reading, w_ / 2, h_ - thick - ui::cap_height(Font::BODY) - ui::px(h_ >= ui::mm(10) ? 20 : 12));
      ui::set_value_font(number_, face);
      ui::set_value(number_, reading);
      const int foot = h_ - thick - ui::px(h_ >= ui::mm(10) ? 12 : 5);
      ui::put(number_, 0, foot - ui::cap_height(face));
      ui::put(word_, ui::value_width(reading, "", face) + ui::mm(1) + ui::px(2), foot - ui::cap_height(Font::TITLE));
      lv_obj_set_size(scale_, w_, thick);
      lv_obj_set_pos(scale_, 0, h_ - thick);
      ui::set_level(scale_, share, {.scale = tessera::Scale::GOOD_TO_BAD});
      return;
    }
    ui::set_ring(ring_, share);
    const bool beside = advice_ != nullptr;
    const int top = beside ? 0 : ui::cap_height(Font::TITLE) + ui::mm(3);
    const int side = std::min(beside ? w_ / 2 : w_, (h_ - top) * 113 / 100);
    lv_obj_set_size(ring_, side, side * 885 / 1000);
    lv_obj_set_pos(ring_, beside ? 0 : (w_ - side) / 2, beside ? (h_ - side * 885 / 1000) / 2 : top);
    const Font face = ui::fit(reading, side / 2, side * 34 / 100);
    ui::set_value_font(number_, face);
    ui::set_value(number_, reading);
    // The number on the circle's own middle, the word where the ring is open.
    lv_obj_set_pos(number_, (side - ui::value_width(reading, "", face)) / 2, (side - ui::cap_height(face)) / 2);
    if (beside) {
      const int x = side + ui::mm(5), wide = w_ - x;
      ui::set_text(advice_, "Cover up until 16:00");
      const int lines = ui::line_height(Font::BODY_LARGE) * std::max(2, std::min(4, (h_ / 2 - ui::mm(6)) / ui::line_height(Font::BODY_LARGE)));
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
      ui::put(word_, (w_ - wide) / 2, top + side * 885 / 1000 - ui::cap_height(Font::BODY_LARGE));
    }
  }

 private:
  const tessera::Plugin *plugin_;
  int w_ = 0, h_ = 0;
  bool tall_ = false;
  lv_obj_t *ring_{}, *scale_{}, *name_{}, *number_{}, *word_{}, *advice_{};
};

tessera::Tile *gauge(const tessera::Plugin *plugin) { return new Gauge(plugin); }

}  // namespace esphome::recipes
