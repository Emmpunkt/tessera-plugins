#pragma once
// What the face is made of: a wheel, a switch and keys, each a few parts of the glass that know where they are.
#include "key.h"
#include "pen.h"

namespace esphome::wake_up {

struct Box {
  int x = 0, y = 0, w = 0, h = 0;
  bool has(tessera::Point p) const { return w && p.x >= x && p.x < x + w && p.y >= y && p.y < y + h; }
};
inline lv_obj_t *lay(lv_obj_t *part, const Box &b) {
  lv_obj_set_pos(part, b.x, b.y);
  lv_obj_set_size(part, b.w, b.h);
  return part;
}
// The largest of these that is no higher than `cap` and holds the words in `width`.
inline Font fitting(const std::string &words, int width, int cap) {
  for (Font f : {Font::VALUE, Font::HEADLINE, Font::BODY_LARGE, Font::TITLE})
    if (ui::cap_height(f) <= cap && ui::text_width(words, f) <= width) return f;
  return Font::BODY;
}
inline void middle(lv_obj_t *label, const std::string &words, Font font, int x, int y) {
  ui::set_font(label, font);
  ui::set_text(label, words);
  ui::put(label, x - ui::text_width(words, font) / 2, y - ui::cap_height(font) / 2);
}

// A number that is a wheel: the one before it stands over it, the next one under it, as far as a finger may pull them to the middle.
class Wheel {
 public:
  // `open`: the numbers beside it are always seen, not only under a finger.
  void make(lv_obj_t *parent, const Box &box, int cap, bool open) {
    box_ = box, cap_ = cap, open_ = open;
    field = lay(ui::block(parent, theme::TRACK), box);
    lv_obj_set_style_radius(field, std::min(ui::mm(3), box.h / 5), 0);
    pitch_ = cap / 2 + (box.h / 2 - cap / 2) / 2;
    const int room = (box.h - cap) / 2;
    small_ = Font::BODY;
    for (Font f : {Font::VALUE, Font::HEADLINE, Font::TITLE, Font::BODY_LARGE})
      if (ui::cap_height(f) <= room * 45 / 100) { small_ = f; break; }
    for (auto *&side : side_) side = ui::label(field, small_, theme::SUBTLE);
    // As large as the widest number may be with air at its sides.
    number_.make(field, theme::INK);
    number_.fit("00", box.w - 2 * (box.w / 8), box.h, cap_);
    cap_ = number_.cap();
    ui::takes_drag(field, tessera::Drags::UP_DOWN);
  }
  // `by`: how far a finger has it from its place, in pixels.
  void show(const std::string &before, const std::string &now, const std::string &after, bool on, bool held, int by) {
    if (now != now_.c_str()) number_.fit(now, box_.w, box_.h, cap_), now_.assign(now.data(), now.size());
    number_.put((box_.w - number_.width()) / 2, (box_.h - number_.cap()) / 2 + by);
    const std::string *beside[] = {&before, &after};
    for (int i = 0; i < 2; ++i) {
      ui::show(side_[i], open_ || held);
      ui::set_color(side_[i], held ? theme::MUTED : theme::SUBTLE);
      middle(side_[i], *beside[i], small_, box_.w / 2, box_.h / 2 + (i ? pitch_ : -pitch_) + by / 2);
    }
    number_.ink(on || held ? theme::INK : theme::MUTED);
  }
  int height() const { return box_.h; }
  int pitch() const { return pitch_; }
  lv_obj_t *field{};

 private:
  Box box_;
  int cap_ = 0, pitch_ = 0;
  bool open_ = false;
  Font small_ = Font::BODY;
  BigWord number_;
  lv_obj_t *side_[2]{};
  tessera::Text now_;
};

// The switch of Tessera's own wide tiles, by its size and its colours.
class Switch {
 public:
  static int width() { return ui::px(ui::large() ? 76 : 48); }
  static int height() { return ui::px(ui::large() ? 40 : 26); }
  void make(lv_obj_t *parent, int x, int y) {
    const int w = width(), h = height(), rim = std::max(2, h / 10);
    pill_ = lay(ui::block(parent, theme::PANEL_TOGGLE_OFF), {x, y, w, h});
    lv_obj_set_style_radius(pill_, LV_RADIUS_CIRCLE, 0);
    knob_ = lay(ui::block(pill_, theme::KNOB), {rim, rim, h - 2 * rim, h - 2 * rim});
    lv_obj_set_style_radius(knob_, LV_RADIUS_CIRCLE, 0);
    ui::takes_taps(pill_);
    const int more = std::max(0, (ui::mm(9) - h) / 2);
    box_ = {x - more, y - more, w + 2 * more, h + 2 * more};  // what a finger may miss it by
  }
  void show(bool on, bool there = true) {
    ui::show(pill_, there);
    there_ = there;
    ui::set_fill(pill_, tessera::Tone::NORMAL, on ? theme::ACCENT : theme::PANEL_TOGGLE_OFF);
    const int rim = std::max(2, height() / 10);
    lv_obj_set_x(knob_, on ? width() - height() + rim : rim);
  }
  bool hit(tessera::Point p) const { return pill_ && there_ && box_.has(p); }

 private:
  lv_obj_t *pill_{}, *knob_{};
  Box box_;
  bool there_ = true;
};

// A day: a letter in a disc, chosen or not. `box`: where a finger finds it.
class Disc {
 public:
  void make(lv_obj_t *parent, const Box &box, const Box &seen) {
    box_ = box, size_ = seen.h;
    field_ = lay(ui::block(parent, theme::TRACK), seen);
    lv_obj_set_style_radius(field_, LV_RADIUS_CIRCLE, 0);
    letter_ = ui::label(field_, Font::BODY, theme::INK);
    ui::takes_taps(field_);
  }
  void show(const std::string &letter, theme::Role ground, bool chosen) {
    ui::set_fill(field_, tessera::Tone::NORMAL, ground);
    ui::set_color(letter_, chosen ? ink_on(ui::color(ground)) : theme::MUTED);
    middle(letter_, letter, fitting(letter, size_ * 7 / 10, ui::cap_height(Font::HEADLINE)), size_ / 2, size_ / 2);
  }
  bool made() const { return field_; }
  bool hit(tessera::Point p) const { return field_ && box_.has(p); }

 private:
  lv_obj_t *field_{}, *letter_{};
  Box box_;
  int size_ = 0;
};

// A key and where a finger finds it.
class Button {
 public:
  void make(lv_obj_t *parent) { key_.make(parent); }
  void show(const Box &box, const std::string &word, theme::Role ground = theme::TRACK, uint32_t icon = 0, Font most = Font::BODY_LARGE) {
    box_ = box;
    ui::show(key_.part(), true);
    key_.fill(ground);
    key_.place(box.x, box.y, box.w, box.h, word, icon, most);
  }
  void hide() {
    if (made()) ui::show(key_.part(), false);
    box_ = {};
  }
  bool made() const { return key_.part(); }
  bool hit(tessera::Point p) const { return box_.has(p); }

 private:
  Key key_;
  Box box_;
};

// What stands on a key of a row, and what it may be shortened to.
struct Word {
  std::string word, brief;
  uint32_t icon = 0;
  theme::Role ground = theme::TRACK;
};
// Keys side by side are one thing: all in the font that fits the longest word, or all in their shorter words, or all icons.
inline void row(Button *keys, const Box *boxes, const Word *words, int count, Font most = Font::BODY_LARGE) {
  for (const bool brief : {false, true})
    for (const Font f : {Font::HEADLINE, Font::BODY_LARGE, Font::BODY}) {
      if (ui::cap_height(f) > ui::cap_height(most)) continue;
      bool fits = true;
      for (int i = 0; i < count; ++i) {
        const std::string &word = brief ? words[i].brief : words[i].word;
        fits = fits && !word.empty() && ui::text_width(word, f) <= boxes[i].w - 2 * std::min(boxes[i].h / 3, ui::mm(3));
      }
      for (int i = 0; fits && i < count; ++i) keys[i].show(boxes[i], brief ? words[i].brief : words[i].word, words[i].ground, 0, f);
      if (fits) return;
    }
  for (int i = 0; i < count; ++i) keys[i].show(boxes[i], words[i].icon ? "" : words[i].word, words[i].ground, words[i].icon);
}

}  // namespace esphome::wake_up
