// Amounts per hour, one of them now: what power costs, how much it rains, how many steps. This hour is ink, the hours
// somebody waits for (the cheap ones) are green, the others rest, pale; and one sentence says until when. Amounts nobody
// acts on (rain) take one hue for all, and `now` for this hour.
#include "recipes.h"

namespace esphome::recipes {

using tessera::Font;
using tessera::Hue;
namespace ui = tessera::ui;

class Hours : public tessera::Tile {
 public:
  explicit Hours(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width;
    h_ = c.height;
    tall_ = h_ >= ui::mm(26) || h_ * 10 > w_ * 7;
    page_ = tall_ && h_ >= ui::mm(48) && w_ >= ui::mm(50);
    bars_ = ui::bars(c.parent, Hue::GREY);
    if (w_ >= ui::mm(110)) quiet_ = Font::BODY_LARGE;  // large glass is read from across the room
    name_ = ui::label(c.parent, tall_ ? Font::TITLE : Font::BODY, tall_ ? theme::INK : theme::MUTED);
    price_ = ui::value(c.parent, Font::VALUE);
    advice_ = ui::label(c.parent, page_ ? advice_face() : tall_ && w_ >= ui::mm(40) ? Font::TITLE : Font::BODY, theme::MUTED);
    if (tall_)
      for (auto &hour : hour_) hour = ui::label(c.parent, quiet_, theme::MUTED);
  }

  void on_state(JsonObjectConst) override {
    static const float DAY[] = {21, 19, 18, 17, 17, 19, 24, 29, 31, 27, 22, 17, 13, 11, 12, 16, 22, 30, 36, 38, 34, 29, 26, 23};
    constexpr int NOW = 14, CHEAP = 18;
    const std::string price = "0.12", unit = "\xE2\x82\xAC";  // the euro sign, before the number
    ui::set_text(name_, "Power now");
    // A cell shows the hours that count; more room, more of the day.
    const int most = std::clamp(w_ / (tall_ ? ui::mm(2) : ui::mm(4)), 6, 24), from = std::clamp(NOW - most / 4, 0, 24 - most);
    Hue hues[24];
    for (int hour = 0; hour < 24; ++hour) hues[hour] = hour == NOW ? Hue::INK : DAY[hour] < CHEAP ? Hue::GREEN : Hue::GREY;
    ui::set_bars(bars_, {DAY + from, size_t(most)}, {.now = NOW - from, .hues = hues + from});
    if (!tall_) return flat(price, unit);
    say(w_);
    // With the width for it the sentence stands beside the name, and the bars get its line.
    const int said = ui::text_width("Cheap until 16:00", Font::TITLE);
    const bool beside = w_ >= ui::mm(40) && !page_ && said + ui::text_width("Power now", Font::TITLE) + ui::mm(6) < w_;
    int y = ui::put(name_, 0, 0, beside ? w_ - said - ui::mm(3) : w_);
    if (beside) ui::put(advice_, w_ - said, 0, said + 1);
    const Font face = ui::fit(price, w_ * 3 / 4, h_ * 24 / 100, unit);
    ui::set_value_font(price_, face);
    ui::set_value(price_, price, unit, true);
    y = ui::put(price_, 0, y + ui::mm(2) + ui::px(2));
    // The bars take at least two fifths of the tile; the sentence, and then the hours, only when that leaves them it.
    const int line = ui::mm(2) + ui::cap_height(page_ ? advice_face() : Font::BODY);
    const bool spoken = beside || h_ - y - line - ui::mm(3) >= h_ * 2 / 5;
    ui::show(advice_, spoken);
    if (spoken && !beside) y = ui::put(advice_, 0, y + ui::mm(w_ >= ui::mm(110) ? 4 : 2), w_);
    y += ui::mm(3);
    const int words = ui::cap_height(quiet_) + ui::mm(1) + ui::px(3);
    const bool named = h_ - words - y >= h_ * 2 / 5;
    lv_obj_set_size(bars_, w_, h_ - (named ? words : 0) - y);
    lv_obj_set_pos(bars_, 0, y);
    if (!named) return;
    // The hour under the bar it belongs to, and at least twice its own width from one to the next.
    const int wide = ui::text_width("20:00", quiet_), room = std::max(2, w_ / (wide * 5 / 2));
    int step = 3;
    while (most / step >= room) step += 3;
    int at = 0;
    for (int hour = from; hour < from + most && at < 8; ++hour) {
      if (hour % step) continue;
      const std::string text = std::to_string(hour) + ":00";
      const auto bar = ui::bar_span(bars_, hour - from);
      const int own = ui::text_width(text, quiet_);
      ui::set_text(hour_[at], text);
      ui::put(hour_[at++], std::clamp(bar.x + (bar.width - own) / 2, 0, w_ - own), ui::FOOT);
    }
  }

 private:
  Font advice_face() const { return w_ >= ui::mm(110) ? Font::HEADLINE : Font::BODY_LARGE; }
  // The whole sentence where it fits, else the half that says what to do.
  void say(int width) {
    const bool whole = ui::text_width("Cheap until 16:00", page_ ? advice_face() : Font::BODY) < width;
    ui::set_text(advice_, whole ? "Cheap until 16:00" : "Until 16:00");
  }

  void flat(const std::string &price, const std::string &unit) {
    const bool roomy = h_ >= ui::mm(10);
    const int text = std::max(w_ * (w_ > 3 * h_ ? 34 : 50) / 100, std::max(ui::value_width(price, unit, Font::HEADLINE), ui::text_width("Power now", Font::BODY) + 1)), gap = ui::mm(2);
    const int foot = roomy ? ui::cap_height(Font::BODY) + ui::mm(1) + ui::px(4) : 0;
    const Font face = ui::fit(price, text, h_ - ui::cap_height(Font::BODY) - ui::px(8) - foot, unit);
    ui::set_value_font(price_, face);
    ui::set_value(price_, price, unit, true);
    ui::put(name_, 0, 0, text);
    ui::put(price_, 0, h_ - foot - ui::cap_height(face));
    ui::show(advice_, roomy);
    say(text);
    if (roomy) ui::put(advice_, 0, ui::FOOT, text);
    lv_obj_set_size(bars_, w_ - text - gap, h_);
    lv_obj_set_pos(bars_, text + gap, 0);
  }

  const tessera::Plugin *plugin_;
  int w_ = 0, h_ = 0;
  bool tall_ = false, page_ = false;
  Font quiet_ = Font::BODY;
  lv_obj_t *bars_{}, *name_{}, *price_{}, *advice_{}, *hour_[8]{};
};

tessera::Tile *hours(const tessera::Plugin *plugin) { return new Hours(plugin); }

}  // namespace esphome::recipes
