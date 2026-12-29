// The window a tap opens: the same answer as the tile, larger, with room to choose how far back it looks. The tile's hero is
// the window's hero, in the same hue, so a person sees that this is the tile opened.
//
//   standing or square   the number, the sentence, the line, the hours, the choice, three facts at the foot
//   low and wide         the words and the facts at the left, the line and the choice at the right
#include "recipes.h"

namespace esphome::recipes {

using tessera::Font;
using tessera::Hue;
namespace ui = tessera::ui;

class Window : public tessera::Card {
 public:
  explicit Window(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void open(const tessera::CardContext &c) override {
    w_ = c.width;
    h_ = c.height;
    price_ = ui::value(c.parent, Font::VALUE);
    // One size for all three sentences, the largest in which the longest stands whole.
    said_face_ = ui::text_width(LONGEST, Font::BODY_LARGE) <= left() ? Font::BODY_LARGE : Font::BODY;
    change_ = ui::label(c.parent, said_face_);
    line_ = ui::graph(c.parent, Hue::GREEN);
    for (auto &hour : hour_) hour = ui::label(c.parent, Font::BODY, theme::MUTED);
    // The choice: one track, and the chosen one a block on it. Not three keys beside each other.
    track_ = ui::block(c.parent, theme::TRACK);
    lv_obj_set_style_radius(track_, LV_RADIUS_CIRCLE, 0);
    chosen_ = ui::block(track_, theme::CARD);
    lv_obj_set_style_radius(chosen_, LV_RADIUS_CIRCLE, 0);
    for (auto &span : span_) span = ui::label(track_, Font::BODY);
    for (int i = 0; i < FACTS; ++i) {
      fact_[i] = ui::label(c.parent, Font::BODY, theme::MUTED);
      said_[i] = ui::label(c.parent, Font::BODY_LARGE);
    }
    lay();
    paint();
  }

  void on_tap() override {
    const tessera::Point at = tessera::tap_point();
    if (at.y < track_y_ - ui::mm(1) || at.y > track_y_ + track_h_ + ui::mm(1) || at.x < track_x_ || at.x >= track_x_ + track_w_) return;
    chose_ = std::clamp(int((at.x - track_x_) * SPANS / track_w_), 0, SPANS - 1);
    paint();
  }

 private:
  static constexpr int SPANS = 3, FACTS = 3, HOURS = 4;
  static constexpr const char *LONGEST = "+13.9% this week";

  bool beside() const { return w_ * 2 > h_ * 3; }
  int left() const { return beside() ? w_ * 38 / 100 : w_; }

  void lay() {
    const bool beside = this->beside();
    const int left = this->left(), x = beside ? left + ui::mm(6) : 0;
    face_ = ui::fit("66,214", left * (beside ? 100 : 62) / 100, h_ * (beside ? 24 : 15) / 100, "$");
    ui::set_value_font(price_, face_);
    int y = ui::put(price_, 0, 0);
    y = ui::put(change_, 0, y + ui::mm(3), left);
    // The facts on the foot: at the left under the words when it lies down, over the whole width when it stands.
    const int value = ui::cap_height(Font::BODY_LARGE), word = ui::cap_height(Font::BODY), gap = ui::mm(1) + ui::px(4);
    const int fact = value + gap + word;
    int foot = h_;
    for (int i = 0; i < FACTS; ++i) {
      if (beside) {  // rows: the word at the left, the value on the right edge
        const int row = std::max(ui::mm(6), value + ui::mm(3)), at = h_ - (FACTS - i) * row + (row - value);
        ui::put(fact_[i], 0, at + value - word);
        fact_y_[i] = at;
        fact_right_ = left;
      } else {
        ui::put(fact_[i], w_ * i / FACTS, h_ - fact);
        ui::put(said_[i], w_ * i / FACTS, h_ - value);
      }
    }
    if (!beside) foot -= fact + ui::mm(5);
    track_h_ = ui::mm(8);
    track_x_ = x;
    track_w_ = w_ - x;
    track_y_ = foot - track_h_;
    lv_obj_set_pos(track_, x, track_y_);
    lv_obj_set_size(track_, track_w_, track_h_);
    hours_y_ = track_y_ - ui::mm(4) - word;
    const int top = beside ? 0 : y + ui::mm(4);
    lv_obj_set_pos(line_, x, top);
    lv_obj_set_size(line_, w_ - x, hours_y_ - ui::mm(2) - top);
    x_ = x;
  }

  void paint() {
    static const float DAY[] = {61.2f, 61.0f, 61.4f, 61.1f, 60.7f, 60.9f, 61.6f, 62.4f, 62.2f, 62.9f, 63.3f, 63.1f,
                                62.7f, 62.8f, 63.6f, 64.4f, 64.1f, 64.0f, 64.6f, 65.3f, 65.1f, 65.9f, 66.4f, 66.2f};
    static const float WEEK[] = {58.1f, 58.9f, 58.4f, 59.6f, 61.2f, 60.4f, 59.8f, 61.5f, 62.7f, 62.1f, 61.3f, 63.0f, 64.6f, 66.2f};
    static const float YEAR[] = {41.0f, 44.5f, 52.3f, 61.0f, 67.5f, 63.2f, 58.4f, 60.9f, 55.1f, 57.7f, 63.9f, 66.2f};
    static const char *const SPAN[] = {"Day", "Week", "Year"};
    static const char *const SAID[] = {"+8.2% today", "+13.9% this week", "+61.5% this year"};
    static const char *const UNDER[][HOURS] = {{"18:00", "2:00", "10:00", "Now"}, {"Tue", "Thu", "Sat", "Now"}, {"Jan", "May", "Sep", "Now"}};
    static const char *const FACT[] = {"Low", "High", "Opened"};
    static const char *const NUMBER[][FACTS] = {{"60,702", "66,418", "61,204"}, {"58,087", "66,418", "58,121"}, {"40,951", "67,512", "41,003"}};
    ui::set_value(price_, "66,214", "$", true);
    ui::set_text(change_, SAID[chose_]);
    ui::set_color(change_, Hue::GREEN);
    if (chose_ == 0) ui::set_graph(line_, {DAY, 24});
    if (chose_ == 1) ui::set_graph(line_, {WEEK, 14});
    if (chose_ == 2) ui::set_graph(line_, {YEAR, 12});
    for (int i = 0; i < HOURS; ++i) {
      ui::set_text(hour_[i], UNDER[chose_][i]);
      ui::put(hour_[i], x_ + (w_ - x_ - ui::text_width(UNDER[chose_][i], Font::BODY)) * i / (HOURS - 1), hours_y_);
    }
    const int inset = ui::px(3), wide = track_w_ / SPANS;
    lv_obj_set_pos(chosen_, wide * chose_ + inset, inset);
    lv_obj_set_size(chosen_, wide - 2 * inset, track_h_ - 2 * inset);
    for (int i = 0; i < SPANS; ++i) {
      ui::set_text(span_[i], SPAN[i]);
      ui::set_color(span_[i], i == chose_ ? theme::INK : theme::MUTED);
      ui::put(span_[i], wide * i + (wide - ui::text_width(SPAN[i], Font::BODY)) / 2, (track_h_ - ui::cap_height(Font::BODY)) / 2);
    }
    for (int i = 0; i < FACTS; ++i) {
      ui::set_text(fact_[i], FACT[i]);
      ui::set_text(said_[i], NUMBER[chose_][i]);
      if (fact_right_) ui::put(said_[i], fact_right_ - ui::text_width(NUMBER[chose_][i], Font::BODY_LARGE), fact_y_[i]);
    }
  }

  const tessera::Plugin *plugin_;
  int w_ = 0, h_ = 0, x_ = 0, chose_ = 0, hours_y_ = 0, fact_right_ = 0, fact_y_[FACTS]{};
  int track_x_ = 0, track_y_ = 0, track_w_ = 0, track_h_ = 0;
  Font face_ = Font::VALUE, said_face_ = Font::BODY_LARGE;
  lv_obj_t *price_{}, *change_{}, *line_{}, *hour_[HOURS]{}, *track_{}, *chosen_{}, *span_[SPANS]{}, *fact_[FACTS]{}, *said_[FACTS]{};
};

tessera::Card *window(const tessera::Plugin *plugin) { return new Window(plugin); }

}  // namespace esphome::recipes
