#pragma once
// The largest thing on a tile, in one of two forms: minutes with their unit, or a few words that say what to do.
#include "pen.h"

namespace esphome::stand_up {

class Hero {
 public:
  void make(lv_obj_t *parent, Font quiet) {
    quiet_ = quiet;
    number_ = ui::value(parent, Font::VALUE);
    unit_ = ui::label(parent, Font::HEADLINE, theme::MUTED);
    words_.make(parent);
  }
  // As large as they go in this room. The digits come in steps, and the unit beside them often costs one. So for the larger step
  // the unit is set smaller, or it begins the line under the number: `under`, "min, at 05:33", where there is room for that line.
  void minutes(int n, const char *unit, int w, int h, const std::string &under = "") {
    words_.away();
    told_ = false;
    ui::show(number_, true);
    const std::string number = std::to_string(n), widest = n < 100 ? "44" : "144";  // so it keeps its size from 45 down to 1
    Font face = ui::fit(widest, w, h, unit);
    form_ = WHOLE;
    for (Font f : {Font::DIGITS_PAGE, Font::DIGITS_LARGE, Font::DIGITS_CARD, Font::DIGITS}) {
      if (ui::cap_height(f) <= ui::cap_height(face)) break;
      const int alone = ui::value_width(widest, "", f);
      const bool beside = alone + ui::mm(1) + ui::text_width(unit, Font::HEADLINE) <= w;
      if (ui::cap_height(f) > h || !ui::covers(widest, f) || alone > w || (!beside && under.empty())) continue;
      form_ = beside ? BESIDE : UNDER;
      face = f;
      break;
    }
    cap_ = ui::cap_height(face);
    ui::set_value_font(number_, face);
    ui::set_value(number_, number, form_ == WHOLE ? unit : "");
    ui::show(unit_, form_ != WHOLE);
    if (form_ == WHOLE) return;
    ui::set_font(unit_, form_ == UNDER ? quiet_ : Font::HEADLINE);
    told_ = form_ == UNDER && ui::text_width(under, quiet_) <= w;
    ui::set_text(unit_, told_ ? under.c_str() : unit);
    unit_x_ = ui::value_width(number, "", face) + ui::mm(1);
  }
  void words(const std::string &text, int w, int h, int lines = 3) {
    ui::show(number_, false);
    ui::show(unit_, false);
    told_ = false;
    form_ = WORDS;
    words_.fit(text, w, h, lines);
  }
  // The top of it at y; returns where it ends.
  int put(int x, int y) {
    if (form_ == WORDS) return words_.put(x, y) + words_.tail();
    const int foot = ui::put(number_, x, y);
    if (form_ == BESIDE) ui::put(unit_, x + unit_x_, foot - ui::cap_height(Font::HEADLINE));
    return form_ == UNDER ? ui::put(unit_, x, foot + ui::mm(2) + ui::px(2)) : foot;
  }
  // How high it is, for a hero that stands on something instead of under it.
  int height() const { return form_ == WORDS ? words_.height() + words_.tail() : cap_; }
  bool told() const { return told_; }  // `under` is on the tile

 private:
  // WHOLE: the unit is part of the number, in the size that goes with it.
  enum Form : uint8_t { WHOLE, BESIDE, UNDER, WORDS } form_ = WHOLE;
  lv_obj_t *number_{}, *unit_{};
  Headline words_;
  Font quiet_ = Font::BODY;
  int cap_ = 0, unit_x_ = 0;
  bool told_ = false;
};

}  // namespace esphome::stand_up
