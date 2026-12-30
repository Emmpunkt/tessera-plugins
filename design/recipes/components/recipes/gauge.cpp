// A reading on a scale everybody knows: UV, pollen, a battery, a tank.
//
//   lowest     a cell of a 2.8-inch screen: the number as high as the tile, its word and the scale beside it
//   flat       the name, the number with its word, the scale on the foot; with the width, what to do about it at the right
//   tall       a ring with the reading in it; lying down, the words beside it; standing with room, over it
//   page       lying down on large glass: the word as large as a headline, and the day's hours under it, which are why
#include "pen.h"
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
    if (!tall_) number_ = ui::value(c.parent, Font::VALUE);
    word_ = ui::label(c.parent, tall_ ? Font::BODY_LARGE : Font::TITLE, tall_ ? theme::MUTED : theme::INK);
    low_ = h_ < ui::mm(10);
    if (!tall_ && !low_ && w_ >= ui::mm(40)) advice_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    over_ = tall_ && h_ - w_ * 885 / 1000 >= ui::mm(22);
    if (tall_ && (over_ || w_ > h_ * 14 / 10)) advice_ = ui::text(c.parent, Font::BODY_LARGE, theme::MUTED);
    if (tall_) reading_.make(c.parent);
    if (tall_ && advice_ && !over_) large_.make(c.parent);
    if (tall_ && advice_ && !over_ && h_ >= ui::mm(60) && w_ >= ui::mm(110)) {
      hours_ = ui::bars(c.parent, Hue::ORANGE);
      for (auto &hour : hour_) hour = ui::label(c.parent, Font::BODY_LARGE, theme::MUTED);
    }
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
    const int left = beside ? 0 : (w_ - side) / 2, over = beside ? (h_ - side * 885 / 1000) / 2 : h_ - side * 885 / 1000;
    lv_obj_set_pos(ring_, left, over);
    // The number on the circle's own middle, a third of it high at every size (the fonts have steps, a ring has none), the
    // word where the ring is open.
    reading_.fit(reading, side / 2, side * 32 / 100);
    reading_.put(left + (side - reading_.width()) / 2, over + (side - reading_.height()) / 2);
    if (over_) {
      // The ring keeps the foot and the full width; what it means has the room over it.
      ui::set_font(word_, ui::fit("High", w_, ui::mm(9)));
      ui::set_color(word_, theme::INK);
      ui::set_text(advice_, "Cover up until 18:00");
      int y = ui::put(name_, 0, 0, w_);
      ui::set_color(name_, theme::MUTED);
      y = ui::put(word_, 0, y + ui::mm(3), w_);
      ui::put(advice_, 0, y + ui::mm(2) + ui::px(3), w_);
    } else if (beside) {
      words(side + ui::mm(hours_ ? 10 : 6));
    } else {
      ui::put(name_, 0, 0, w_);
      const int wide = ui::text_width("High", Font::BODY_LARGE);
      ui::put(word_, (w_ - wide) / 2, ui::FOOT);
    }
  }

 private:
  // Beside the ring, from x to the right edge. This half of the tile is read from as far away as the ring, so its word is
  // the largest the screen has and nothing in it is small.
  void words(int x) {
    const int wide = w_ - x, gap = ui::mm(3);
    Font said = Font::HEADLINE;
    if (ui::text_width("Cover up until 18:00", said) > wide && ui::text_width("until 18:00", said) > wide) said = Font::BODY_LARGE;
    const bool whole = ui::text_width("Cover up until 18:00", said) <= wide;
    ui::set_text(advice_, whole ? "Cover up until 18:00" : "Cover up\nuntil 18:00");  // broken here: LVGL would break the time at its colon
    ui::set_font(advice_, said);
    lv_obj_set_height(advice_, (whole ? 1 : 2) * ui::line_height(said));  // the lines it has: a box too low ends in dots
    ui::set_color(name_, theme::MUTED);
    ui::show(word_, false);
    if (hours_) return page(x, wide);
    large_.fit("High", wide, h_ * 27 / 100);
    const int block = ui::cap_height(Font::TITLE) + gap + large_.height() + gap + ui::cap_height(said) + (whole ? 0 : ui::line_height(said));
    int y = ui::put(name_, x, (h_ - block) / 2, wide);
    y = large_.put(x, y + gap);
    ui::put(advice_, x, y + gap, wide);
  }

  // The words from the top, the hours on the foot: the ring says how strong the sun is now, they say for how long.
  void page(int x, int wide) {
    static const float DAY[] = {0.4f, 1.2f, 2.6f, 4.1f, 5.4f, 6.3f, 6.6f, 6, 4.8f, 3.2f, 1.7f, 0.7f, 0.2f};  // 8:00 to 20:00
    constexpr int FROM = 8, NOW = 15, MOST = sizeof(DAY) / sizeof(DAY[0]);
    ui::set_font(name_, Font::HEADLINE);
    int y = ui::put(name_, x, 0, wide);
    large_.fit("High", wide, h_ * 20 / 100);
    y = large_.put(x, y + ui::mm(5));
    y = ui::put(advice_, x, y + ui::mm(5), wide);
    const int label = ui::cap_height(Font::BODY_LARGE) + ui::mm(2), top = y + ui::mm(8);
    lv_obj_set_size(hours_, wide, h_ - label - top);
    lv_obj_set_pos(hours_, x, top);
    ui::set_bars(hours_, {DAY, size_t(MOST)}, {.now = NOW - FROM});
    for (int i = 0; i < 5; ++i) {
      const std::string text = std::to_string(FROM + 3 * i) + ":00";
      const int own = ui::text_width(text, Font::BODY_LARGE);
      const auto bar = ui::bar_span(hours_, 3 * i);
      ui::set_text(hour_[i], text);
      ui::put(hour_[i], x + std::clamp(bar.x + (bar.width - own) / 2, 0, wide - own), ui::FOOT);
    }
  }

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
      ui::set_text(advice_, "Cover up until 18:00");
      ui::put(advice_, w_ - ui::text_width("Cover up until 18:00", Font::BODY), foot - ui::cap_height(Font::BODY));
    }
    lv_obj_set_size(scale_, w_, thick);
    lv_obj_set_pos(scale_, 0, h_ - thick);
    ui::set_level(scale_, share, {.scale = tessera::Scale::GOOD_TO_BAD});
  }

  const tessera::Plugin *plugin_;
  int w_ = 0, h_ = 0;
  bool tall_ = false, low_ = false, over_ = false;
  lv_obj_t *ring_{}, *scale_{}, *name_{}, *number_{}, *word_{}, *advice_{}, *hours_{}, *hour_[5]{};
  BigWord reading_, large_;
};

tessera::Tile *gauge(const tessera::Plugin *plugin) { return new Gauge(plugin); }

}  // namespace esphome::recipes
