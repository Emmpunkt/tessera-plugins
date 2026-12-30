#pragma once
// It rings. Somebody is half asleep, so there is one time and two keys, and the larger one is the one they want. Whatever else a hand
// hits (the glass beside it, the close key) snoozes too: only Stop stops it.
#include "parts.h"
#include "wake_up.h"

namespace esphome::wake_up {

class Ringing : public tessera::Popup {
 public:
  explicit Ringing(WakeUp *plugin) : plugin_(plugin) {}

  void open(const tessera::PopupContext &c) override {
    const int w = c.width, h = c.height, gap = ui::mm(2);
    lv_obj_t *room = lay(ui::block(c.parent, theme::RAISED), {0, 0, w, h});  // as high as it may be
    lv_obj_set_style_radius(room, 0, 0);
    const bool lies = w >= h;
    const int keys = lies ? h * 44 / 100 : h * 54 / 100, y = h - keys;
    time_.make(room, theme::INK);
    std::string time = plugin_->clock_at(plugin_->alarms.bell.first);
    if (const size_t space = time.find(' '); space != std::string::npos) time.resize(space);
    time_.fit(time, w - 2 * c.corner, (y - gap) * 74 / 100);
    time_.put((w - time_.width()) / 2, (y - gap - time_.cap()) / 2);
    if (lies) {
      const int stop = w * 36 / 100;
      snooze_ = {0, y, w - stop - gap, keys}, stop_ = {w - stop, y, stop, keys};
    } else {
      const int stop = keys * 38 / 100;
      snooze_ = {0, y, w, keys - stop - gap}, stop_ = {0, h - stop, w, stop};
    }
    key(room, snooze_, big_[0], plugin_->text("snooze"), tessera::format(plugin_->text("n_min"), plugin_->snooze_minutes()), theme::ACCENT, theme::ON_ACCENT);
    key(room, stop_, big_[1], plugin_->text("stop"), "", theme::TRACK, theme::INK);
  }
  void on_tap() override { stop_.has(tessera::tap_point()) ? plugin_->up() : plugin_->snooze(); }
  void on_dismiss() override { plugin_->snooze(); }

 private:
  void key(lv_obj_t *room, const Box &b, BigWord &word, const std::string &name, const std::string &under, theme::Role fill, theme::Role ink) {
    auto *field = lay(ui::block(room, fill), b);
    lv_obj_set_style_radius(field, std::min(ui::mm(4), b.h / 4), 0);
    ui::takes_taps(field);
    const int cap = std::min(b.h * 26 / 100, ui::mm(8));
    word.make(field, ink);
    word.fit(name, b.w - 2 * ui::mm(3), b.h, ui::pictures() ? cap : std::min(cap, ui::cap_height(Font::VALUE)));  // without PSRAM the font's own letters
    const Font small = fitting(under, b.w * 8 / 10, word.cap() * 7 / 10);
    const int more = under.empty() ? 0 : ui::mm(3) + ui::cap_height(small), y = (b.h - word.cap() - more) / 2;
    word.put((b.w - word.width()) / 2, y + word.cap() - word.rise());
    if (under.empty()) return;
    auto *label = ui::label(field, small, ink);
    ui::set_text(label, under);
    ui::put(label, (b.w - ui::text_width(under, small)) / 2, y + word.cap() + ui::mm(3));
  }
  WakeUp *plugin_;
  BigWord time_, big_[2];
  Box snooze_, stop_;
};

}  // namespace esphome::wake_up
