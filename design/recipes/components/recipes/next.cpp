// What comes first, and what comes after it: a train, a match, a parcel, a bin. The first is the tile; the rest are quiet
// rows under it, as many as fit whole.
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
    tall_ = h_ >= ui::mm(24);
    badge_ = ui::badge(c.parent, 0xF00ED, Hue::INDIGO, h_ < ui::mm(10));
    title_ = ui::label(c.parent, tall_ && w_ >= ui::mm(40) ? Font::HEADLINE : Font::TITLE);
    when_ = ui::label(c.parent, tall_ && w_ >= ui::mm(40) ? Font::BODY_LARGE : Font::BODY, theme::MUTED);
    wait_ = ui::value(c.parent, Font::VALUE);
    if (!tall_) return;
    const int head = lv_obj_get_style_height(badge_, LV_PART_MAIN) + ui::mm(3);
    face_ = w_ >= ui::mm(34) ? Font::BODY_LARGE : Font::BODY;  // a narrow tile keeps its words whole
    // As many rows as fit whole; they share the room, so the last one ends on the tile's foot and none is left over.
    rows_ = std::clamp((h_ - head) / std::max(ui::mm(7), ui::line_height(face_) + ui::mm(2)), 0, MOST);
    row_ = rows_ ? (h_ - head) / rows_ : 0;
    for (int i = 0; i < rows_; ++i) {
      rule_[i] = ui::block(c.parent, theme::LINE);
      what_[i] = ui::label(c.parent, face_);
      at_[i] = ui::label(c.parent, face_, theme::MUTED);
    }
  }

  void on_state(JsonObjectConst) override {
    static const char *const WHAT[] = {"Dentist", "Football practice", "Dinner with Eva", "Bins out", "Train to Utrecht", "Piano lesson", "Haircut", "Parents' evening"};
    static const char *const WHEN[] = {"14:30", "16:15", "19:00", "20:00", "Wed 8:04", "Wed 16:00", "Thu 9:30", "Thu 19:30"};
    ui::set_text(title_, WHAT[0]);
    ui::set_text(when_, "Today at 14:30");
    const int disc = lv_obj_get_style_height(badge_, LV_PART_MAIN), x = disc + ui::mm(2);
    const bool counts = w_ >= ui::mm(34);
    const int wait = counts ? ui::value_width("25", "min", Font::VALUE) : 0, words = w_ - x - (counts ? wait + ui::mm(3) : 0);
    const int block = ui::cap_height(tall_ && w_ >= ui::mm(40) ? Font::HEADLINE : Font::TITLE) + ui::mm(1) + ui::px(3) +
                      ui::cap_height(Font::BODY);
    const int middle = tall_ ? disc / 2 : h_ / 2;
    lv_obj_set_pos(badge_, 0, middle - disc / 2);
    const int y = ui::put(title_, x, middle - block / 2, words);
    ui::put(when_, x, y + ui::mm(1) + ui::px(3), words);
    if (counts) {
      ui::set_value(wait_, "25", "min");
      ui::put(wait_, w_ - wait, middle - ui::cap_height(Font::VALUE) / 2);
    } else lv_obj_add_flag(wait_, LV_OBJ_FLAG_HIDDEN);
    // The rows stand at the foot, so the last one ends on the tile's own edge.
    for (int i = 0; i < rows_; ++i) {
      const int top = h_ - (rows_ - i) * row_, wide = ui::text_width(WHEN[i + 1], face_);
      lv_obj_set_size(rule_[i], w_, 1);
      lv_obj_set_pos(rule_[i], 0, top);
      ui::set_text(what_[i], WHAT[i + 1]);
      ui::set_text(at_[i], WHEN[i + 1]);
      const int line = top + (row_ - ui::cap_height(face_)) / 2;
      ui::put(what_[i], 0, line, w_ - wide - ui::mm(2));
      ui::put(at_[i], w_ - wide, line, wide + 1);
    }
  }

 private:
  static constexpr int MOST = 7;
  const tessera::Plugin *plugin_;
  int w_ = 0, h_ = 0, row_ = 0, rows_ = 0;
  bool tall_ = false;
  Font face_ = Font::BODY;
  lv_obj_t *badge_{}, *title_{}, *when_{}, *wait_{}, *rule_[MOST]{}, *what_[MOST]{}, *at_[MOST]{};
};

tessera::Tile *next(const tessera::Plugin *plugin) { return new Next(plugin); }

}  // namespace esphome::recipes
