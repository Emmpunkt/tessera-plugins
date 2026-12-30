#include "my_plugin.h"
#include <cstdio>
#include <string>

namespace esphome::my_plugin {

using tessera::Font;
namespace ui = tessera::ui;

// Days since 1970-01-01 for a date (Howard Hinnant's days_from_civil): the difference of two of these is whole days.
static long days_from_civil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const long era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + static_cast<long>(doe) - 719468;
}

// The tile: what happens at the top, how many days still, as large as the tile lets it, on its foot.
//
// It is made the way every tile is (design/SKILL.md): one hero, two quiet lines, the left edge, the whole room. create()
// makes the parts once; on_tick() fills them, and the setters of tessera::ui change a part only when it differs.
class DaysTile : public tessera::Tile {
 public:
  explicit DaysTile(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    width_ = c.width;
    height_ = c.height;
    unsigned y = 0, m = 0, d = 0;
    const char *date = c.options["date"] | "";
    has_date_ = sscanf(date, "%u-%u-%u", &y, &m, &d) == 3 && m >= 1 && m <= 12 && d >= 1 && d <= 31;
    if (has_date_) target_ = days_from_civil(static_cast<int>(y), m, d);
    what_text_ = c.options["what"] | "";
    if (what_text_.empty()) what_text_ = c.name;
    if (what_text_.empty()) what_text_ = plugin_->text("name");

    tall_ = height_ >= ui::mm(24);  // room for the date under the name, and for a number that fills the rest
    what_ = ui::label(c.parent, tall_ ? Font::TITLE : Font::BODY, tall_ ? theme::INK : theme::MUTED);
    when_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    days_ = ui::value(c.parent, Font::VALUE);          // a number and its unit
    word_ = ui::label(c.parent, Font::HEADLINE);       // "Today", when there is nothing to count
  }

  void on_tick(uint32_t epoch) override {
    if (has_date_ && !epoch) return;  // the screen's clock is not set yet
    long left = 0;
    if (has_date_) {
      const tessera::LocalTime now = tessera::local_time(epoch);
      left = target_ - days_from_civil(now.year, static_cast<unsigned>(now.month), static_cast<unsigned>(now.day));
    }
    int y = ui::put(what_, 0, 0, width_);
    if (tall_ && has_date_) {
      ui::set_text(when_, tessera::date_text(static_cast<uint32_t>(target_) * 86400u + 43200u));
      y = ui::put(when_, 0, y + ui::mm(1) + ui::px(4), width_);
    }
    ui::set_text(what_, what_text_);
    ui::show(when_, tall_ && has_date_);

    const bool counts = has_date_ && left > 0;
    ui::show(days_, counts);
    ui::show(word_, !counts);
    const int room = height_ - y - ui::mm(tall_ ? 4 : 1) - ui::px(4);
    if (counts) {
      const std::string number = std::to_string(left), unit = tessera::format(plugin_->text("unit"), left);
      ui::set_value_font(days_, ui::fit(number, width_, room, unit));
      ui::set_value(days_, number, unit);
      ui::put(days_, 0, ui::FOOT);  // its foot on the tile's foot
    } else {
      const std::string word = plugin_->text(!has_date_ ? "no_date" : left == 0 ? "today" : "passed");
      ui::set_font(word_, ui::text_width(word, Font::HEADLINE) <= width_ && ui::cap_height(Font::HEADLINE) <= room ? Font::HEADLINE : Font::TITLE);
      ui::set_text(word_, word);
      ui::put(word_, 0, ui::FOOT, width_);
    }
  }

 private:
  const tessera::Plugin *plugin_;
  int width_ = 0, height_ = 0;
  bool has_date_ = false, tall_ = false;
  long target_ = 0;
  std::string what_text_;
  lv_obj_t *what_{}, *when_{}, *days_{}, *word_{};
};

void MyPlugin::setup() {
  // The id is the tile's id in the manifest; the core makes a DaysTile for every card that shows one.
  add_tile("days_until", [this]() { return new DaysTile(this); });
}

}  // namespace esphome::my_plugin
