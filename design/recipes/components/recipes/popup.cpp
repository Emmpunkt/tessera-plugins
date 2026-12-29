// A popup: something happened, and this is what you can do about it. One badge on the close key's line, one sentence in
// large words, one quieter one, and at most two keys, the main one filled. The card is as high as what stands in it.
#include "recipes.h"

namespace esphome::recipes {

using tessera::Font;
using tessera::Hue;
namespace ui = tessera::ui;

class Done : public tessera::Popup {
 public:
  explicit Done(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void open(const tessera::PopupContext &c) override {
    auto *badge = ui::badge(c.parent, 0xF072A, Hue::INDIGO);
    lv_obj_set_size(badge, c.key, c.key);
    // A sentence of your own, short enough for its line; a name that is not yours goes in ui::text and may take two.
    const char *const what = "The laundry is done", *const more = "Started at 13:10, took 1 h 42 min";
    const Font large = words(what, c.width);
    const Font quiet = ui::text_width(more, Font::BODY_LARGE) <= c.width ? Font::BODY_LARGE : Font::BODY;
    auto *said = ui::label(c.parent, large);
    auto *why = ui::label(c.parent, quiet, theme::MUTED);
    ui::set_text(said, what);
    ui::set_text(why, more);
    int y = ui::put(said, 0, c.key + ui::mm(4), c.width);
    y = ui::put(why, 0, y + ui::mm(2) + ui::px(2), c.width) + ui::mm(5);
    // Two keys on one row, the main one at the right, where the thumb is.
    const int high = std::max(ui::mm(9), ui::line_height(Font::BODY_LARGE) + ui::mm(2)), gap = ui::mm(2), wide = (c.width - gap) / 2;
    key(c.parent, "In 15 min", 0, y, wide, high, theme::TRACK, theme::INK);
    key(c.parent, "Thanks", wide + gap, y, c.width - wide - gap, high, theme::ACCENT, theme::ON_ACCENT);
    keys_ = y;
  }

  void on_tap() override {
    if (tessera::tap_point().y >= keys_) tessera::close_popup(plugin_);  // yours: remind later, or tell Home Assistant
  }

 private:
  // The largest words that fit on one line.
  static Font words(const std::string &text, int width) {
    for (Font f : {Font::HEADLINE, Font::TITLE})
      if (ui::text_width(text, f) <= width) return f;
    return Font::BODY;
  }

  static void key(lv_obj_t *parent, const char *text, int x, int y, int w, int h, theme::Role fill, theme::Role ink) {
    auto *block = ui::block(parent, fill);
    lv_obj_set_style_radius(block, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_pos(block, x, y);
    lv_obj_set_size(block, w, h);
    ui::takes_taps(block);
    auto *word = ui::label(block, Font::BODY_LARGE, ink);
    ui::set_text(word, text);
    ui::put(word, (w - ui::text_width(text, Font::BODY_LARGE)) / 2, (h - ui::cap_height(Font::BODY_LARGE)) / 2);
  }

  const tessera::Plugin *plugin_;
  int keys_ = 0;
};

tessera::Popup *done(const tessera::Plugin *plugin) { return new Done(plugin); }

}  // namespace esphome::recipes
