#pragma once
// One coin, in one of four forms. Its parts are made once; lay() gives each its words and its place, from what is known now.
//
//   STACK    the name and the change on one line, the price, the line of the day under them
//   BESIDE   the words at the left, the line at the right
//   LARGE    the highest and the lowest written at the line, the hours under it, and facts at the foot where there is room
//   ROW      a coin in a list: its name, a small line, its price over the change
#include <algorithm>
#include <cstring>
#include "coin_watch.h"

namespace esphome::coin_watch {

using tessera::Font;
using tessera::Hue;
namespace ui = tessera::ui;

enum class Form : uint8_t { STACK, BESIDE, LARGE, ROW };

struct Box {
  int x = 0, y = 0, w = 0, h = 0;
};

// What every coin on a tile reads.
struct Scene {
  CoinWatch *plugin;
  char currency[8] = "eur";
  bool stale = false;  // the last known prices: all of it in grey
  bool named = false;  // the card's title says the name already
  std::string text(const char *key) const { return plugin->text(key); }
  std::string sign() const { return text((std::string("sign_") + currency).c_str()); }
  // A sum with its currency before it; one of letters keeps a space: €905 B, CHF 905 B.
  std::string money(const std::string &sum) const { return sign() + (isalpha(uint8_t(sign()[0])) ? " " : "") + sum; }
};

// What coins of the same form have in common, so that they look like one thing: the size of their prices, and how wide their
// words are, which puts their lines under each other. CoinView::agree() of each coin first, then lay().
struct Common {
  Font price = Font::DIGITS_PAGE;
  int words = 0, figures = 0;
};

class CoinView {
 public:
  int coin = 0;
  Form form = Form::STACK;
  Box box;

  void make(lv_obj_t *parent, int which, Form as, Box at) {
    coin = which, form = as, box = at;
    line_ = ui::graph(parent, Hue::GREY);
    rest_ = lv_line_create(parent);
    name_ = ui::label(parent, Font::TITLE);
    price_ = ui::value(parent, Font::TITLE);
    change_ = ui::label(parent, Font::BODY, theme::MUTED);
    if (form == Form::ROW || form == Form::LARGE) symbol_ = ui::label(parent, Font::BODY, theme::MUTED);
    if (form != Form::LARGE) return;
    note_ = ui::label(parent, Font::BODY, theme::MUTED);
    for (auto &l : mark_) l = ui::label(parent, Font::BODY, theme::MUTED);
    for (auto &l : hour_) l = ui::label(parent, Font::BODY, theme::MUTED);
    for (auto &l : fact_) l = ui::label(parent, Font::BODY, theme::MUTED);
    for (auto &l : said_) l = ui::label(parent, Font::TITLE);
  }

  // Takes the smallest price and the widest words of all: first every coin of the form, then lay().
  void agree(const Coin &c, const Scene &s, Common &all) const {
    const std::string price = digits(c, s);
    if (form == Form::ROW) {
      all.figures = std::max({all.figures, ui::text_width(price, name_font()), ui::text_width(change_text(c, s, quiet_font()), quiet_font())});
      return;
    }
    if (form == Form::LARGE) return;
    const bool beside = form == Form::BESIDE;
    const int w = beside ? box.w * 46 / 100 : box.w, name = ui::cap_height(Font::TITLE);
    const int h = beside && !low() ? std::min(box.h * 40 / 100, box.h - name - ui::cap_height(quiet_font()) - under_words() - ui::mm(2))
                                   : std::max(ui::mm(3), box.h * 22 / 100);
    if (const Font own = ui::fit(price, w, h, s.sign()); ui::cap_height(own) < ui::cap_height(all.price)) all.price = own;
    const int called = std::min(w, ui::text_width(c.name, Font::TITLE)), change = ui::text_width(change_text(c, s, quiet_font()), quiet_font());
    all.words = std::max({all.words, ui::value_width(price, s.sign(), all.price), low() ? called + ui::mm(2) + change : std::max(called, change)});
  }

  void lay(const Coin &c, const Scene &s, const Common &all) {
    const Day &day = s.plugin->day(c.id, s.currency);
    version_ = day.version;
    moves_ = !s.stale && std::isfinite(c.change);
    hue_ = !moves_ ? Hue::GREY : c.change < 0 ? Hue::RED : Hue::GREEN;
    ui::set_color(line_, hue_);
    ui::set_color(name_, s.stale ? theme::MUTED : theme::INK);
    ui::set_color(price_, s.stale ? theme::MUTED : theme::INK);
    moves_ ? ui::set_color(change_, hue_) : ui::set_color(change_, theme::MUTED);
    switch (form) {
      case Form::STACK: return stack(c, s, day, all);
      case Form::BESIDE: return beside(c, s, day, all);
      case Form::LARGE: return large(c, s, day);
      case Form::ROW: return row(c, s, day, all);
    }
  }
  // Out of the way of a sentence that takes the tile. lay() shows again what it draws.
  void hide() {
    for (lv_obj_t *part : {line_, rest_, name_, symbol_, price_, change_, note_, mark_[0], mark_[1]})
      if (part) ui::show(part, false);
    for (auto &l : hour_) if (l) ui::show(l, false);
    for (int i = 0; i < 3; ++i)
      if (fact_[i]) ui::show(fact_[i], false), ui::show(said_[i], false);
  }
  // Whether the line of its day came in since it was drawn.
  bool old(const Coin &c, const Scene &s) const { return s.plugin->day(c.id, s.currency).version != version_; }

  // How high the words of a row are, in ordinary letters or in those of large glass.
  static int row_height(bool grand) { return ui::cap_height(grand ? Font::HEADLINE : Font::TITLE) + under_words() + ui::cap_height(grand ? Font::BODY_LARGE : Font::BODY); }
  void grand(bool is) { grand_ = is; }

 private:
  // Beside its line, in a tile with room for two lines of words and not for three: the change stands behind the name.
  bool low() const { return form == Form::BESIDE && box.h < ui::mm(10); }
  static int under_words() { return ui::mm(1) + ui::px(4); }  // between a line of words and the one under it
  Font name_font() const { return grand_ ? Font::HEADLINE : Font::TITLE; }
  Font quiet_font() const { return grand_ || (form == Form::BESIDE && box.h >= ui::mm(16)) ? Font::BODY_LARGE : Font::BODY; }

  // The price; in a low cell a large one leaves its cents to the line beside it.
  std::string digits(const Coin &c, const Scene &s) const {
    const bool tight = form == Form::STACK && box.h < ui::mm(10) && c.price >= 1000;
    return price_text(*s.plugin, c.price, tight ? 10000 : NAN);
  }
  static std::string change_text(const Coin &c, const Scene &s, Font font, int decimals = 2) {
    return std::isfinite(c.change) ? signed_text(c.change, number_text(*s.plugin, c.change, decimals) + "%", font) : "";
  }
  // The name where it fits, else the symbol.
  static std::string name_for(const Coin &c, Font font, int room) { return ui::text_width(c.name, font) <= room || !c.symbol[0] ? c.name : c.symbol; }

  // A label with its words, by the top of its capitals and its left or its right edge. No words, no label. Returns their foot.
  static int say(lv_obj_t *label, const std::string &words, Font font, int x, int y, bool right = false) {
    ui::show(label, !words.empty());
    ui::set_font(label, font);
    ui::set_text(label, words);
    const int w = ui::text_width(words, font) + 1;
    return ui::put(label, right ? x - w : x, y, w);
  }
  int price(const Coin &c, const Scene &s, Font font, int x, int y) {
    const std::string words = digits(c, s);
    ui::show(price_, !words.empty());
    ui::set_value_font(price_, font);
    ui::set_value(price_, words, form == Form::ROW ? "" : s.sign(), true);
    return ui::put(price_, x, y);
  }

  // The day as a line, up to now. `yesterday`: the dotted line at the price of 24 hours ago. `under`: room kept free under the
  // lowest point, for a word. Before the day is here a dotted line keeps its place.
  void draw_day(const Coin &c, const Day &day, Box at, bool yesterday, bool dot, int under = 0) {
    const bool room = at.w >= ui::mm(6) && at.h >= ui::mm(2), drawn = day.count > 0 && std::isfinite(c.price);
    ui::show(line_, room && drawn);
    ui::show(rest_, room && !drawn);
    if (!room) return;
    if (!drawn) return rest(at);
    lv_obj_set_pos(line_, at.x, at.y);
    lv_obj_set_size(line_, at.w, at.h);
    float values[Day::MOST + 1];
    std::copy_n(day.close, day.count, values);
    values[day.count] = c.price;
    tessera::GraphLook look;
    look.dot = dot;
    if (yesterday) look.line = c.open();
    highest_ = lowest_ = day.count;
    for (int i = 0; i < day.count; ++i) {
      if (values[i] > values[highest_]) highest_ = i;
      if (values[i] < values[lowest_]) lowest_ = i;
    }
    if (under) {  // the scale goes on under the lowest point, and so does the colour under the line
      const float low = std::fmin(values[lowest_], look.line);
      look.low = low - (values[highest_] - low) * under / std::max(1, at.h - under);
    }
    ui::set_graph(line_, {values, size_t(day.count + 1)}, look);
  }
  void rest(Box at) {
    ends_[1].x = at.w;
    lv_line_set_points(rest_, ends_, 2);
    lv_obj_set_pos(rest_, at.x, at.y + at.h * 6 / 10);
    lv_obj_set_style_line_color(rest_, ui::color(theme::MUTED), 0);
    lv_obj_set_style_line_width(rest_, std::max(1, ui::px(1)), 0);
    lv_obj_set_style_line_dash_width(rest_, ui::px(3), 0);
    lv_obj_set_style_line_dash_gap(rest_, ui::px(4), 0);
  }

  void stack(const Coin &c, const Scene &s, const Day &day, const Common &all) {
    const int gap = ui::mm(1) + ui::px(3), name = ui::cap_height(Font::TITLE);
    // One decimal less where the name's line has no room for two beside even the symbol.
    std::string change = change_text(c, s, Font::BODY);
    if (ui::text_width(c.symbol, Font::TITLE) + gap + ui::text_width(change, Font::BODY) > box.w) change = change_text(c, s, Font::BODY, 1);
    say(change_, change, Font::BODY, box.x + box.w, box.y + name - ui::cap_height(Font::BODY), true);
    say(name_, name_for(c, Font::TITLE, box.w - gap - ui::text_width(change, Font::BODY)), Font::TITLE, box.x, box.y);
    // The line under the price; in a cell too low for that, beside it.
    const int high = ui::cap_height(all.price), top = box.y + name + ui::mm(2), foot = box.y + box.h;
    if (const int under = top + high + ui::mm(2); foot - under >= ui::mm(4)) {
      price(c, s, all.price, box.x, top);
      return draw_day(c, day, {box.x, under, box.w, foot - under}, foot - under >= ui::mm(6), true);
    }
    price(c, s, all.price, box.x, foot - high);
    const int left = box.x + ui::value_width(digits(c, s), s.sign(), all.price) + ui::mm(2), above = box.y + name + ui::px(5);
    draw_day(c, day, {left, above, box.x + box.w - left, foot - above}, false, true);
  }

  void beside(const Coin &c, const Scene &s, const Day &day, const Common &all) {
    const int foot = box.y + box.h, change = ui::cap_height(quiet_font());
    const std::string moved = change_text(c, s, quiet_font());
    say(name_, name_for(c, Font::TITLE, all.words), Font::TITLE, box.x, box.y);
    if (low()) say(change_, moved, quiet_font(), box.x + all.words, box.y + ui::cap_height(Font::TITLE) - change, true);
    else say(change_, moved, quiet_font(), box.x, foot - change);
    price(c, s, all.price, box.x, foot - (low() ? 0 : change + under_words() + ui::px(3)) - ui::cap_height(all.price));
    const int left = box.x + all.words + ui::mm(3);
    draw_day(c, day, {left, box.y, box.x + box.w - left, box.h}, true, true);
  }

  void row(const Coin &c, const Scene &s, const Day &day, const Common &all) {
    const Font strong = name_font(), quiet = quiet_font();
    const int right = box.x + box.w, foot = box.y + box.h, gap = ui::mm(2);
    // A small line between the two, where the name keeps room to stand in.
    const int wide = box.w >= ui::mm(38) ? std::min(box.w * 30 / 100, box.h * 4) : 0;
    const int room = box.w - all.figures - gap - (wide ? wide + gap : 0);
    // A coin whose name is its symbol (XRP) says it once, in the middle.
    const bool once = !strcasecmp(c.name, c.symbol);
    const std::string name = name_for(c, strong, room);
    say(name_, name, strong, box.x, once ? box.y + (box.h - ui::cap_height(strong)) / 2 : box.y);
    say(symbol_, once ? "" : name == c.symbol ? c.name : c.symbol, quiet, box.x, foot - ui::cap_height(quiet));
    price(c, s, strong, right - ui::value_width(digits(c, s), "", strong), box.y);
    say(change_, change_text(c, s, quiet), quiet, right, foot - ui::cap_height(quiet), true);
    draw_day(c, day, {right - all.figures - gap - wide, box.y, wide, box.h}, false, false);
  }

  void large(const Coin &c, const Scene &s, const Day &day) {
    const bool vast = box.h >= ui::mm(75) && box.w >= ui::mm(75);
    const Font quiet = vast ? Font::BODY_LARGE : Font::BODY, strong = vast ? Font::HEADLINE : Font::TITLE;
    const int small = ui::cap_height(quiet), gap = vast ? ui::mm(4) : ui::mm(2) + ui::px(3);
    int y = box.y;
    if (!s.named) {
      const std::string name = name_for(c, Font::HEADLINE, box.w);
      y = say(name_, name, Font::HEADLINE, box.x, y);
      say(symbol_, name == c.symbol ? "" : c.symbol, Font::BODY_LARGE, box.x + ui::text_width(name, Font::HEADLINE) + ui::mm(1), y - ui::cap_height(Font::BODY_LARGE));
      y += gap;
    }
    y = price(c, s, ui::fit(digits(c, s), box.w * 3 / 4, std::max(box.h * 15 / 100, ui::cap_height(Font::VALUE)), s.sign()), box.x, y) + gap;
    // The change in parts of a hundred and in money, and since when.
    std::string change = change_text(c, s, Font::BODY_LARGE);
    if (const float more = c.price - c.open(); std::isfinite(more)) change += "   " + signed_text(more, s.money(price_text(*s.plugin, more, c.price)), Font::BODY_LARGE);
    const int wide = ui::text_width(change, Font::BODY_LARGE) + ui::mm(2);
    const std::string note = s.text(s.stale ? "old" : "past_day");
    y = say(change_, change, Font::BODY_LARGE, box.x, y);
    say(note_, !change.empty() && wide + ui::text_width(note, Font::BODY) <= box.w ? note : "", Font::BODY, box.x + wide, y - ui::cap_height(Font::BODY));
    y += gap;

    int foot = box.y + box.h;
    if (box.h >= ui::mm(46)) foot = facts(c, s, foot, quiet, strong) - ui::mm(4);
    const bool hours = foot - y >= ui::mm(15), marks = foot - y >= ui::mm(12);
    if (hours) foot -= small + ui::mm(2);
    const int word = marks ? small + ui::mm(1) + ui::px(3) : 0;  // room for the highest price over the line and for the lowest under it
    draw_day(c, day, {box.x, y + word, box.w, foot - y - word}, true, true, word);
    const bool drawn = day.count > 0 && std::isfinite(c.price);
    mark(0, marks && drawn ? price_text(*s.plugin, c.high) : "", highest_, y + word, quiet);
    mark(1, marks && drawn ? price_text(*s.plugin, c.low) : "", lowest_, y + word, quiet);
    write_hours(s, day, hours && drawn, foot + ui::mm(2), quiet);
  }
  // Three facts on equal columns, a quiet word over each. Returns their top.
  int facts(const Coin &c, const Scene &s, int foot, Font quiet, Font strong) {
    const char *const keys[] = {"cap", "volume", "peak"};
    const float values[] = {c.cap, c.volume, c.peak};
    const int line = foot - ui::cap_height(strong), top = line - under_words() - ui::cap_height(quiet);
    for (int i = 0; i < 3; ++i) {
      const bool known = std::isfinite(values[i]) && values[i] > 0;
      say(fact_[i], known ? s.text(keys[i]) : "", quiet, box.x + box.w * i / 3, top);
      say(said_[i], known ? s.money(i == 2 ? price_text(*s.plugin, values[i]) : sum_text(*s.plugin, values[i])) : "", strong, box.x + box.w * i / 3, line);
    }
    return top;
  }
  // The day's highest price over its top, and its lowest under its foot.
  void mark(int which, const std::string &words, int index, int graph_y, Font font) {
    const tessera::Point at = words.empty() ? tessera::Point{0, 0} : ui::graph_point(line_, index);
    const int w = ui::text_width(words, font) + 1, away = ui::mm(1) + ui::px(3);
    say(mark_[which], words, font, box.x + std::clamp(at.x - w / 2, 0, std::max(0, box.w - w)),
        graph_y + at.y + (which ? away : -away - ui::cap_height(font)));
  }
  // Every sixth hour of the clock at its place in the day, and now at the end.
  void write_hours(const Scene &s, const Day &day, bool there, int y, Font font) {
    const std::string now = s.text("now");
    const int right = box.w - ui::text_width(now, font) - 1;
    say(hour_[0], there ? now : "", font, box.x + right, y);
    for (int i = 1; i < HOURS; ++i) ui::show(hour_[i], false);
    if (!there || !day.first) return;
    const tessera::LocalTime t = tessera::local_time(day.first);
    uint32_t at = day.first + ((6 - t.hour % 6) * 60 - t.minute) * 60 - t.second;
    for (int i = 1; i < HOURS; at += 6 * 3600) {
      const int index = (at - day.first + Day::STEP / 2) / Day::STEP;
      if (index >= day.count) return;
      const std::string words = tessera::clock_text(at);
      const int w = ui::text_width(words, font) + 1, x = ui::graph_point(line_, index).x - w / 2;
      if (x >= 0 && x + w + ui::mm(2) <= right) say(hour_[i++], words, font, box.x + x, y);
    }
  }

  static constexpr int HOURS = 5;
  lv_obj_t *line_{}, *rest_{}, *name_{}, *symbol_{}, *price_{}, *change_{}, *note_{};
  lv_obj_t *mark_[2]{}, *hour_[HOURS]{}, *fact_[3]{}, *said_[3]{};
  lv_point_precise_t ends_[2]{};
  Hue hue_ = Hue::GREY;
  bool moves_ = false, grand_ = false;
  int highest_ = 0, lowest_ = 0;
  uint32_t version_ = 0;
};

}  // namespace esphome::coin_watch
