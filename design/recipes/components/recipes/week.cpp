// A row for each day, its range on one scale: a week's temperatures, tides, opening hours. The bars line up, so the eye
// reads the week before it reads a number. A whole page has room for the answer too: the warmest day, large.
#include "recipes.h"

namespace esphome::recipes {

using tessera::Font;
using tessera::Hue;
namespace ui = tessera::ui;

class Week : public tessera::Tile {
 public:
  explicit Week(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width;
    h_ = c.height;
    face_ = w_ >= ui::mm(45) ? Font::BODY_LARGE : Font::BODY;
    name_ = ui::label(c.parent, Font::TITLE);
    head_ = ui::cap_height(Font::TITLE) + ui::mm(3);
    if (h_ >= ui::mm(60)) {
      best_ = ui::value(c.parent, Font::DIGITS);
      said_ = ui::label(c.parent, Font::BODY_LARGE, theme::MUTED);
      ui::set_value_font(best_, ui::fit("26\xC2\xB0", w_ / 2, h_ * 18 / 100));
      ui::set_value(best_, "26\xC2\xB0");
      ui::set_text(said_, "Friday, the warmest day");
      const int y = ui::put(best_, 0, head_);
      head_ = ui::put(said_, 0, y + ui::mm(2) + ui::px(3), w_) + ui::mm(6);
    }
    const int cap = ui::cap_height(face_), least = std::max(ui::mm(5), ui::line_height(face_) + ui::px(4));
    rows_ = std::clamp(1 + (h_ - head_ - cap) / least, 1, MOST);
    for (int i = 0; i < rows_; ++i) {
      day_[i] = ui::label(c.parent, face_, theme::INK);
      low_[i] = ui::label(c.parent, face_, theme::MUTED);
      high_[i] = ui::label(c.parent, face_);
      bar_[i] = ui::level(c.parent, Hue::ORANGE);
    }
  }

  void on_state(JsonObjectConst) override {
    static const char *const DAY[] = {"Today", "Wed", "Thu", "Fri", "Sat", "Sun", "Mon"};
    static const int LOW[] = {11, 9, 12, 14, 13, 10, 8}, HIGH[] = {19, 17, 22, 26, 24, 18, 15};
    ui::set_text(name_, "This week");
    ui::put(name_, 0, 0, w_);
    const int cap = ui::cap_height(face_);
    // The first row under the head, the last one's words on the tile's foot, the rest evenly between.
    const int pitch = rows_ > 1 ? (h_ - head_ - cap) / (rows_ - 1) : 0;
    const int day = ui::text_width("Today", face_) + ui::mm(3), number = ui::text_width("26\xC2\xB0", face_), gap = ui::mm(2);
    const int thick = std::clamp(pitch / 5, std::max(ui::px(6), ui::mm(1)), ui::mm(2));
    for (int i = 0; i < rows_; ++i) {
      const int y = h_ - cap - (rows_ - 1 - i) * pitch, middle = y + cap / 2;
      const std::string low = std::to_string(LOW[i]) + "\xC2\xB0", high = std::to_string(HIGH[i]) + "\xC2\xB0";
      ui::set_text(day_[i], DAY[i]);
      ui::set_text(low_[i], low);
      ui::set_text(high_[i], high);
      ui::put(day_[i], 0, y, day);
      ui::put(low_[i], day + number - ui::text_width(low, face_), y);
      ui::put(high_[i], w_ - ui::text_width(high, face_), y);
      const int x = day + number + gap;
      lv_obj_set_size(bar_[i], w_ - number - gap - x, thick);
      lv_obj_set_pos(bar_[i], x, middle - thick / 2);
      ui::set_level(bar_[i], (HIGH[i] - 8) / 18.0f, {.from = (LOW[i] - 8) / 18.0f});
    }
  }

 private:
  static constexpr int MOST = 7;
  const tessera::Plugin *plugin_;
  int w_ = 0, h_ = 0, rows_ = 0, head_ = 0;
  Font face_ = Font::BODY;
  lv_obj_t *name_{}, *best_{}, *said_{}, *day_[MOST]{}, *low_[MOST]{}, *high_[MOST]{}, *bar_[MOST]{};
};

tessera::Tile *week(const tessera::Plugin *plugin) { return new Week(plugin); }

}  // namespace esphome::recipes
