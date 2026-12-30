// What comes first, and what comes after it: a train, a match, a parcel, a bin. Two fields, hard against each other: the one
// that comes next in a full colour, with how long still as large as it goes; the rest quiet on the card, as many rows as fit whole.
//
//   cell       all colour: what, and how long still
//   standing   all colour: what at the top, how long still large on the foot
//   narrow     the colour on top, the rows under it
//   wide       the colour at the left, the rows at the right over the whole height
#include "recipes.h"
#include "pen.h"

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
    form_ = w_ >= ui::mm(55) || (w_ >= ui::mm(45) && h_ >= ui::mm(17) && w_ * 2 > h_ * 3) ? WIDE : h_ < ui::mm(14) || (h_ < ui::mm(17) && w_ >= ui::mm(34)) ? CELL : h_ < ui::mm(24) ? STANDING : NARROW;
    const bool page = h_ >= ui::mm(48) && w_ >= ui::mm(50);
    name_ = page || (form_ == NARROW && w_ >= ui::mm(34)) ? Font::HEADLINE : Font::TITLE;
    quiet_ = page || (form_ == NARROW && w_ >= ui::mm(34)) ? Font::BODY_LARGE : Font::BODY;
    row_face_ = page && w_ >= ui::mm(110) ? Font::HEADLINE : w_ >= ui::mm(34) ? Font::BODY_LARGE : Font::BODY;
    const theme::Role ink = Field::ink(HUE);
    field_.make(c.parent);
    wait_.make(field_.room(), ink);
    title_ = ui::label(field_.room(), name_, ink);
    when_ = ui::label(field_.room(), quiet_, ink);
    unit_ = ui::label(field_.room(), quiet_, ink);
    for (int i = 0; i < MOST; ++i) {
      rule_[i] = ui::block(c.parent, theme::LINE);
      what_[i] = ui::label(c.parent, row_face_);
      at_[i] = ui::label(c.parent, row_face_, theme::MUTED);
    }
  }

  void on_state(JsonObjectConst) override {
    ui::set_text(title_, WHAT[0]);
    switch (form_) {
      case CELL:
      case STANDING:
        field_.fill(HUE);
        next(w_, h_);
        return rows(0, 0, h_);
      case WIDE: {
        const int left = w_ * 40 / 100;
        field_.fill(HUE, Field::LEFT, left);
        next(left - field_.margin(), h_);
        const int x = left + std::max(field_.margin(), ui::mm(4));
        return rows(x, w_ - x, 0);
      }
      case NARROW: {
        const int top = h_ * 46 / 100;
        field_.fill(HUE, Field::TOP, top);
        next(w_, top - field_.margin());
        return rows(0, w_, top + std::max(field_.margin(), ui::mm(3)));
      }
    }
  }

  void on_tap() override {
    const auto *plugin = plugin_;
    tessera::show_popup(plugin, [plugin]() { return done(plugin); });
  }

 private:
  enum Form : uint8_t { CELL, STANDING, NARROW, WIDE };
  static constexpr Hue HUE = Hue::INDIGO;
  static constexpr int MOST = 7;
  static constexpr const char *WHAT[] = {"Dentist", "Football practice", "Dinner with Eva", "Bins out", "Train to Utrecht", "Piano lesson", "Haircut", "Parents' evening"};
  static constexpr const char *WHEN[] = {"14:30", "16:15", "19:00", "20:00", "Wed 8:04", "Wed 16:00", "Thu 9:30", "Thu 19:30"};

  // What comes next, in this room from the tile's corner: what and when at the top, how long still on the foot. Where there is no
  // height for both, how long still goes to the right of them.
  void next(int w, int h) {
    const int cap = ui::cap_height(name_), small = ui::cap_height(quiet_), gap = ui::mm(1) + ui::px(3);
    const int words = cap + gap + small, left = h - words - ui::mm(3);
    const bool beside = left < ui::cap_height(Font::VALUE);
    const int unit = ui::text_width("min", quiet_) + ui::mm(1);
    wait_.fit("25", beside ? w * 42 / 100 - unit : w - unit, beside ? std::min(h, ui::mm(12)) : std::min(left, h * 62 / 100));
    ui::set_text(unit_, "min");
    const int foot = beside ? (h + wait_.rise()) / 2 : h, x = beside ? w - unit - wait_.width() : 0;
    wait_.put(x, foot - wait_.rise());
    ui::put(unit_, x + wait_.width() + ui::mm(1), foot - small);
    const int room = beside ? x - ui::mm(2) : w;
    // The day goes before the hour does: a time cut with dots says nothing.
    ui::set_text(when_, ui::text_width("Today at 14:30", quiet_) <= room ? "Today at 14:30" : "14:30");
    const int y = ui::put(title_, 0, beside ? (h - words) / 2 : 0, room);
    ui::put(when_, 0, y + gap, room);
  }

  // Rows from `top` to the foot: as many as fit whole, sharing the room, the first one's words at its top and the last one's on
  // the tile's foot.
  void rows(int x, int w, int top) {
    // The largest of its letters in which every name is whole.
    for (; row_face_ != Font::BODY; row_face_ = row_face_ == Font::HEADLINE ? Font::BODY_LARGE : Font::BODY) {
      bool whole = true;
      for (int i = 1; i <= MOST; ++i) whole &= ui::text_width(WHAT[i], row_face_) + ui::text_width(WHEN[i], row_face_) + ui::mm(2) < w;
      if (whole) break;
    }
    const int cap = ui::cap_height(row_face_), least = std::max(ui::mm(7), ui::line_height(row_face_) + ui::mm(2));
    const int room = h_ - top;
    const int n = w < ui::mm(8) || room < cap ? 0 : std::min((room + least - cap) / least, MOST);
    const int pitch = n < 2 ? least : (room - cap) / (n - 1);
    for (int i = 0; i < MOST; ++i) {
      const bool there = i < n, line = there && i;
      ui::show(rule_[i], line);
      ui::show(what_[i], there);
      ui::show(at_[i], there);
      if (!there) continue;
      const int y = top + i * pitch, wide = ui::text_width(WHEN[i + 1], row_face_);
      lv_obj_set_size(rule_[i], w, 1);
      lv_obj_set_pos(rule_[i], x, y - (pitch - cap) / 2);
      for (auto *l : {what_[i], at_[i]}) ui::set_font(l, row_face_);
      ui::set_text(what_[i], WHAT[i + 1]);
      ui::set_text(at_[i], WHEN[i + 1]);
      ui::put(what_[i], x, y, w - wide - ui::mm(2));
      ui::put(at_[i], x + w - wide, y, wide + 1);
    }
  }

  const tessera::Plugin *plugin_;
  int w_ = 0, h_ = 0;
  Form form_ = CELL;
  Field field_;
  BigWord wait_;
  Font name_ = Font::TITLE, quiet_ = Font::BODY, row_face_ = Font::BODY;
  lv_obj_t *title_{}, *when_{}, *unit_{}, *rule_[MOST]{}, *what_[MOST]{}, *at_[MOST]{};
};

tessera::Tile *next(const tessera::Plugin *plugin) { return new Next(plugin); }

}  // namespace esphome::recipes
