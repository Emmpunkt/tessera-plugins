// What comes first, and what comes after it: a train, a match, a parcel, a bin. How long still is the hero, or the thing
// itself where there is no room for both; what comes after are quiet rows, as many as fit whole.
//
//   cell       the badge, what and when; with the width, how long still at the right
//   standing   what and when at the top, how long still large on the foot; with the width, the rows at the right
//   tall       what and when with how long still at the right, the rows under them
//   page       standing: how long still as large as it goes, what and when under it, the rows to the foot; lying down on
//              large glass: that at the left, the rows over the whole height at the right
#include "recipes.h"

namespace esphome::recipes {

using tessera::Font;
using tessera::Hue;
namespace ui = tessera::ui;

class Next : public tessera::Tile {
 public:
  explicit Next(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width;
    h_ = c.height;
    form_ = h_ < ui::mm(14) || (h_ < ui::mm(17) && w_ >= ui::mm(34) && w_ < ui::mm(55)) ? CELL
            : h_ < ui::mm(24) && (w_ < ui::mm(34) || w_ >= ui::mm(55)) ? STANDING
            : h_ >= ui::mm(48) && w_ >= ui::mm(110) ? WIDE
            : h_ >= ui::mm(48) && w_ >= ui::mm(50) ? PAGE
                                                    : TALL;
    const bool large = w_ >= ui::mm(40) && (form_ >= TALL || (form_ == CELL && h_ >= ui::mm(14)));
    name_ = large ? Font::HEADLINE : Font::TITLE;
    quiet_ = large ? Font::BODY_LARGE : Font::BODY;
    badge_ = ui::badge(c.parent, 0xF00ED, Hue::INDIGO, h_ < ui::mm(10));
    title_ = ui::label(c.parent, name_);
    when_ = ui::label(c.parent, quiet_, theme::MUTED);
    wait_ = ui::value(c.parent, Font::VALUE);
    row_face_ = form_ == WIDE ? Font::HEADLINE : w_ >= ui::mm(34) ? Font::BODY_LARGE : Font::BODY;  // a narrow tile keeps its words whole
    for (int i = 0; i < MOST; ++i) {
      rule_[i] = ui::block(c.parent, theme::LINE);
      what_[i] = ui::label(c.parent, row_face_);
      at_[i] = ui::label(c.parent, row_face_, theme::MUTED);
    }
  }

  void on_state(JsonObjectConst) override {
    ui::set_text(title_, WHAT[0]);
    ui::set_value(wait_, "25", "min");
    const int disc = lv_obj_get_style_height(badge_, LV_PART_MAIN);
    switch (form_) {
      case CELL: {
        head(0, w_, h_ / 2, w_ >= ui::mm(34));
        return rows(0, w_, h_);
      }
      case STANDING: {
        const bool two = w_ >= ui::mm(55);
        const int left = two ? w_ * 44 / 100 : w_, x = two ? left + ui::mm(5) : 0;
        head(0, left, disc / 2, false);
        size_wait(left, h_ - disc - ui::mm(3));
        ui::put(wait_, 0, ui::FOOT);
        return rows(x, w_ - x, two ? 0 : h_, false);
      }
      case WIDE: {
        // Two halves with one job each: what is next, and what comes after it.
        const int left = w_ * 42 / 100, x = left + ui::mm(10);
        head(0, left, disc / 2, false);
        size_wait(left, h_ * 36 / 100);
        ui::put(wait_, 0, ui::FOOT);
        return rows(x, w_ - x, 0, false);
      }
      case TALL:
        head(0, w_, disc / 2, w_ >= ui::mm(34));
        return rows(0, w_, disc + ui::mm(3));
      case PAGE: {
        size_wait(w_ - disc - ui::mm(4), h_ * 24 / 100);
        int y = ui::put(wait_, 0, 0);
        lv_obj_set_pos(badge_, w_ - disc, 0);
        y = ui::put(title_, 0, y + ui::mm(3), w_);
        ui::set_text(when_, "Today at 14:30");
        y = ui::put(when_, 0, y + ui::mm(1) + ui::px(3), w_);
        return rows(0, w_, y + ui::mm(4));
      }
    }
  }

  void on_tap() override {
    const auto *plugin = plugin_;
    tessera::show_popup(plugin, [plugin]() { return done(plugin); });
  }

 private:
  enum Form : uint8_t { CELL, STANDING, TALL, PAGE, WIDE };
  static constexpr int MOST = 7;
  static constexpr const char *WHAT[] = {"Dentist", "Football practice", "Dinner with Eva", "Bins out", "Train to Utrecht", "Piano lesson", "Haircut", "Parents' evening"};
  static constexpr const char *WHEN[] = {"14:30", "16:15", "19:00", "20:00", "Wed 8:04", "Wed 16:00", "Thu 9:30", "Thu 19:30"};

  // The badge with what and when beside it, around the line `middle`; how long still at the right edge when `counts`.
  void head(int x, int w, int middle, bool counts) {
    const int disc = lv_obj_get_style_height(badge_, LV_PART_MAIN), text = x + disc + ui::mm(2), gap = ui::mm(1) + ui::px(3);
    const int wait = counts ? ui::value_width("25", "min", Font::VALUE) : 0;
    const int words = x + w - text - (counts ? wait + ui::mm(3) : 0);
    // How long still is what one looks for: without room for it at the right it is the second line. The day goes before the
    // hour does: a time cut with dots says nothing.
    const bool apart = counts || form_ == STANDING || form_ == WIDE;
    ui::set_text(when_, !apart ? "In 25 min" : ui::text_width("Today at 14:30", quiet_) < words ? "Today at 14:30" : "At 14:30");
    lv_obj_set_pos(badge_, x, middle - disc / 2);
    const int y = ui::put(title_, text, middle - (ui::cap_height(name_) + gap + ui::cap_height(quiet_)) / 2, words);
    ui::put(when_, text, y + gap, words);
    ui::show(wait_, apart);
    if (counts) ui::put(wait_, x + w - wait, middle - ui::cap_height(Font::VALUE) / 2);
  }

  void size_wait(int w, int h) { ui::set_value_font(wait_, ui::fit("25", w, h, "min")); }

  // Rows from `top` to the foot: as many as fit whole, sharing the room, the last one's words on the tile's foot. `ruled`
  // puts a hairline over the first too, where something stands above it.
  void rows(int x, int w, int top, bool ruled = true) {
    const int cap = ui::cap_height(row_face_), least = std::max(ui::mm(7), ui::line_height(row_face_) + ui::mm(2));
    const int room = h_ - top;
    const int n = std::clamp(ruled ? (room + (least - cap) / 2) / least : (room + least - cap) / least, 0, MOST);
    const int pitch = n < 2 ? least : ruled ? (2 * room - cap) / (2 * n - 1) : (room - cap) / (n - 1);
    for (int i = 0; i < MOST; ++i) {
      const bool there = i < n, line = there && (ruled || i);
      ui::show(rule_[i], line);
      ui::show(what_[i], there);
      ui::show(at_[i], there);
      if (!there) continue;
      const int y = h_ - cap - (n - 1 - i) * pitch, wide = ui::text_width(WHEN[i + 1], row_face_);
      lv_obj_set_size(rule_[i], w, 1);
      lv_obj_set_pos(rule_[i], x, y - (pitch - cap) / 2);
      ui::set_text(what_[i], WHAT[i + 1]);
      ui::set_text(at_[i], WHEN[i + 1]);
      ui::put(what_[i], x, y, w - wide - ui::mm(2));
      ui::put(at_[i], x + w - wide, y, wide + 1);
    }
  }

  const tessera::Plugin *plugin_;
  int w_ = 0, h_ = 0;
  Form form_ = CELL;
  Font name_ = Font::TITLE, quiet_ = Font::BODY, row_face_ = Font::BODY;
  lv_obj_t *badge_{}, *title_{}, *when_{}, *wait_{}, *rule_[MOST]{}, *what_[MOST]{}, *at_[MOST]{};
};

tessera::Tile *next(const tessera::Plugin *plugin) { return new Next(plugin); }

}  // namespace esphome::recipes
