// A row for each day, its range on one scale: a week's temperatures, tides, opening hours. The bars line up, so the eye
// reads the week before it reads a number, and a warm day has a warm colour: each degree its own, the same in every week.
// A whole page has room for the answer too: the warmest day, large, over the rows or beside them.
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
    beside_ = h_ >= ui::mm(60) && w_ >= ui::mm(120);
    left_ = beside_ ? w_ * 36 / 100 : 0;
    face_ = beside_ ? Font::HEADLINE : w_ >= ui::mm(45) ? Font::BODY_LARGE : Font::BODY;
    name_ = ui::label(c.parent, Font::TITLE);
    head_ = ui::cap_height(Font::TITLE) + ui::mm(3);
    if (h_ >= ui::mm(60)) {
      best_ = ui::value(c.parent, Font::DIGITS);
      said_ = ui::label(c.parent, beside_ ? Font::HEADLINE : Font::BODY_LARGE, theme::MUTED);
      ui::set_value_font(best_, ui::fit("26\xC2\xB0", beside_ ? left_ : w_ / 2, h_ * (beside_ ? 32 : 18) / 100));
      ui::set_value(best_, "26\xC2\xB0");
      ui::set_text(said_, "Friday, the warmest day");
      const int y = ui::put(best_, 0, head_);
      head_ = ui::put(said_, 0, y + ui::mm(beside_ ? 5 : 2) + ui::px(3), beside_ ? left_ : w_) + ui::mm(6);
      if (beside_) {
        head_ = 0;
        cold_ = ui::label(c.parent, Font::HEADLINE, theme::MUTED);
        ui::set_text(cold_, "Coldest on Monday, 8\xC2\xB0");
        ui::put(cold_, 0, ui::FOOT, left_);
      }
    }
    const int cap = ui::cap_height(face_), least = std::max(ui::mm(5), ui::line_height(face_) + ui::px(4));
    rows_ = std::clamp(1 + (h_ - head_ - cap) / least, 1, MOST);
    // Two rows with a hole between them are no week: a low tile takes three, a little closer.
    if (rows_ < 3) rows_ = std::clamp(1 + (h_ - head_ - cap) / std::max(ui::mm(4), 2 * cap + ui::px(3)), 1, 3);
    for (int i = 0; i < rows_; ++i) {
      day_[i] = ui::label(c.parent, face_, theme::INK);
      low_[i] = ui::label(c.parent, face_, theme::MUTED);
      high_[i] = ui::label(c.parent, face_);
      bar_[i] = ui::level(c.parent, Hue::GREY);
    }
  }

  void on_state(JsonObjectConst) override {
    static const char *const DAY[] = {"Today", "Wed", "Thu", "Fri", "Sat", "Sun", "Mon"};
    static const int LOW[] = {11, 9, 12, 14, 13, 10, 8}, HIGH[] = {19, 17, 22, 26, 24, 18, 15};
    ui::set_text(name_, "This week");
    ui::put(name_, 0, 0, beside_ ? left_ : w_);
    const int cap = ui::cap_height(face_);
    // The first row under the head, the last one's words on the tile's foot, the rest evenly between.
    const int pitch = rows_ > 1 ? (h_ - head_ - cap) / (rows_ - 1) : 0;
    const int day = left_ + ui::text_width("Today", face_) + ui::mm(3), number = ui::text_width("26\xC2\xB0", face_), gap = ui::mm(2);
    const int thick = std::clamp(pitch / 5, std::max(ui::px(6), ui::mm(1)), ui::mm(beside_ ? 4 : 2));
    for (int i = 0; i < rows_; ++i) {
      const int y = h_ - cap - (rows_ - 1 - i) * pitch, middle = y + cap / 2;
      const std::string low = std::to_string(LOW[i]) + "\xC2\xB0", high = std::to_string(HIGH[i]) + "\xC2\xB0";
      ui::set_text(day_[i], DAY[i]);
      ui::set_text(low_[i], low);
      ui::set_text(high_[i], high);
      ui::put(day_[i], left_, y, day - left_);
      ui::put(low_[i], day + number - ui::text_width(low, face_), y);
      ui::put(high_[i], w_ - ui::text_width(high, face_), y);
      const int x = day + number + gap;
      lv_obj_set_size(bar_[i], w_ - number - gap - x, thick);
      lv_obj_set_pos(bar_[i], x, middle - thick / 2);
      // The track is this week, 8 to 26 degrees; its colours are those of -10 to 35, so a mild week is not half red.
      ui::set_level(bar_[i], (HIGH[i] - 8) / 18.0f,
                    {.from = (LOW[i] - 8) / 18.0f, .scale = tessera::Scale::COLD_TO_WARM, .range = true, .low = -18 / 18.0f, .high = 27 / 18.0f});
    }
  }

 private:
  static constexpr int MOST = 7;
  const tessera::Plugin *plugin_;
  bool beside_ = false;
  int w_ = 0, h_ = 0, rows_ = 0, head_ = 0, left_ = 0;
  Font face_ = Font::BODY;
  lv_obj_t *name_{}, *best_{}, *said_{}, *cold_{}, *day_[MOST]{}, *low_[MOST]{}, *high_[MOST]{}, *bar_[MOST]{};
};

tessera::Tile *week(const tessera::Plugin *plugin) { return new Week(plugin); }

}  // namespace esphome::recipes
