// It is time and the tile is not in sight: who sank onto the desk, one sentence, two keys.
#include "stand_up.h"
#include "figure.h"
#include "esphome/core/hal.h"

namespace esphome::stand_up {
namespace {

class Reminder : public tessera::Popup {
 public:
  explicit Reminder(StandUp *plugin) : plugin_(plugin) {}

  void open(const tessera::PopupContext &c) override {
    const std::string more = tessera::format(plugin_->text("popup_text"), plugin_->desk().state() == State::DUE ? plugin_->desk().been(millis()) : plugin_->desk().sit_minutes());
    const char *what = plugin_->text("popup_title");
    const Font large = ui::text_width(what, Font::HEADLINE) <= c.width ? Font::HEADLINE : Font::TITLE;
    const Font quiet = ui::text_width(more, Font::BODY_LARGE) <= c.width ? Font::BODY_LARGE : Font::BODY;
    const int high = std::max(ui::mm(9), ui::line_height(Font::BODY_LARGE) + ui::mm(2)), gap = ui::mm(2);
    // On a small screen the words stand closer, so the figure stays one to look at.
    const bool small = c.height < ui::mm(45);
    const int over = ui::mm(small ? 2 : 4), between = ui::mm(small ? 1 : 2) + ui::px(2), under = ui::mm(small ? 3 : 5);
    const int words = over + ui::cap_height(large) + between + ui::cap_height(quiet) + under + high;
    int tall = std::clamp(c.height - words, c.key, std::max(c.key, ui::mm(24)));
    tall = std::min(tall, Figure::height_at(c.width - c.corner, State::DUE, false));
    figure_.make(c.parent);
    figure_.set(State::DUE, 1, 0);
    figure_.put(0, 0, Figure::width_at(tall, State::DUE, false) + 1, tall, false);
    auto *said = ui::label(c.parent, large);
    auto *why = ui::label(c.parent, quiet, theme::MUTED);
    ui::set_text(said, what);
    ui::set_text(why, more);
    int y = ui::put(said, 0, tall + over, c.width);
    y = ui::put(why, 0, y + between, c.width) + under;
    half_ = (c.width - gap) / 2;
    keys_ = y;
    key(c.parent, plugin_->text("later"), 0, y, half_, high, theme::TRACK, theme::INK);
    key(c.parent, plugin_->text("up"), half_ + gap, y, c.width - half_ - gap, high, theme::ACCENT, theme::ON_ACCENT);
  }
  void on_theme() override { figure_.colour(); }
  void on_tap() override {
    const tessera::Point at = tessera::tap_point();
    if (at.y < keys_) return;
    if (at.x > half_) plugin_->desk().tap(millis(), tessera::epoch());
    else plugin_->desk().later(millis());
    tessera::close_popup(plugin_);
  }

 private:
  static void key(lv_obj_t *parent, const char *text, int x, int y, int w, int h, theme::Role fill, theme::Role ink) {
    auto *block = ui::block(parent, fill);
    lv_obj_set_style_radius(block, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_pos(block, x, y);
    lv_obj_set_size(block, w, h);
    ui::takes_taps(block);
    const Font face = ui::text_width(text, Font::BODY_LARGE) <= w - ui::mm(3) ? Font::BODY_LARGE : Font::BODY;
    auto *word = ui::label(block, face, ink);
    ui::set_text(word, text);
    ui::put(word, (w - ui::text_width(text, face)) / 2, (h - ui::cap_height(face)) / 2);
  }
  StandUp *plugin_;
  Figure figure_;
  int keys_ = 0, half_ = 0;
};

}  // namespace

tessera::Popup *make_reminder(StandUp *plugin) { return new Reminder(plugin); }

}  // namespace esphome::stand_up
