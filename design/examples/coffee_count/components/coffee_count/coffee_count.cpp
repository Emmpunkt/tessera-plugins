// How many cups of coffee have we had today? The answer is a number, and the cup itself: seen from above, with a tulip of
// milk on it that has one layer for every cup of the day. Before the first one the cup stands there empty.
//
//   cell      the number, and the cup at the right
//   wide      and when the last one was, between the two; very wide, the day with its cups
//   block     the cup as large as the tile is high, the words at the left
//   standing  the words over the cup, or the number in one corner and the cup in the other
//   page      all of it, and at the foot the day: a small cup at the hour of each
//
// cup_shape.h knows how dark and how milky each point of a cup is, cup.h paints that as two masks, and here every shape of
// tile gets a layout of its own. In each the cup is poured first: on a small board the words take the memory it leaves.
#include "coffee_count.h"
#include "cup.h"

namespace esphome::coffee_count {
namespace {

// ---- The day. Made up; in a plugin with data these are the fields of `data`.
constexpr int CUPS = 5;
constexpr int AT[CUPS] = {7 * 60 + 35, 9 * 60 + 10, 10 * 60 + 45, 13 * 60 + 5, 15 * 60 + 20};  // minutes of the day
constexpr int YESTERDAY = 4, YESTERDAY_FIRST = 7 * 60 + 45;
constexpr int DAY_FROM = 6 * 60, DAY_TO = 22 * 60;  // the day at the page's foot
constexpr int CLOSEST = 95;                         // minutes between the two cups nearest to each other

std::string time_text(int minute) {
  char text[8];
  snprintf(text, sizeof(text), "%d:%02d", minute / 60, minute % 60);
  return text;
}

// ---- Everything that is drawn: the cup, and the day with a small cup at the hour of each.
class Table : public Drawing {
 public:
  Cup cup, small;
  int cup_x = 0, cup_y = 0;
  int day_x = 0, day_y = 0, day_w = 0;  // the day's line; no width, no day
  int count = 0;
  // Where a cup of this minute has its left edge.
  int at(int minute) const { return day_x + (day_w - small.width()) * (minute - DAY_FROM) / (DAY_TO - DAY_FROM); }

 protected:
  void paint(const Pen &pen) override {
    if (day_w) {
      const int thick = std::max(2, ui::px(3));
      pen.rect(day_x, day_y + small.height() * 46 / 100 - thick / 2, day_w, thick, LV_RADIUS_CIRCLE, lv_color_mix(ui::hue(Hue::ORANGE), ui::card_color(), 80));
      for (int i = 0; i < count; ++i) small.draw(pen, at(AT[i]), day_y);
    }
    cup.draw(pen, cup_x, cup_y);
  }
};

class Coffee : public tessera::Tile {
 public:
  explicit Coffee(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width, h_ = c.height;
    given_name_ = c.name && *c.name ? c.name : plugin_->text("name");
    shape_ = shape_of(w_, h_, c.full);
    if (shape_ == Shape::PAGE && h_ < ui::mm(38)) shape_ = Shape::BLOCK;  // the whole page of a 2.8-inch screen
    ui::set_card_color(tessera::CardColor::ORANGE);
    table_.make(c.parent);
    table_.place(0, 0, w_, h_);
    const bool low = shape_ == Shape::CELL || shape_ == Shape::WIDE;
    name_font_ = low ? Font::BODY : Font::TITLE;
    name_ = ui::label(c.parent, name_font_, low ? theme::MUTED : theme::INK);
    ui::marquee(name_);
    number_ = ui::value(c.parent, Font::VALUE);
    none_.make(c.parent);
    for (auto &l : quiet_) l = ui::label(c.parent, Font::BODY, theme::MUTED);
    for (auto &l : fact_) l = ui::label(c.parent, Font::BODY);
    lay();
  }

  // `cups` shows the made-up day earlier on (preview.yaml).
  void on_state(JsonObjectConst data) override {
    const int count = std::clamp(data["cups"] | CUPS, 0, CUPS);
    if (count == count_) return;
    count_ = count;
    lay();
  }
  void on_theme() override { table_.again(); }

 private:
  void lay() {
    for (auto *l : quiet_) ui::show(l, false);
    for (auto *l : fact_) ui::show(l, false);
    table_.day_w = 0;
    table_.count = count_;
    switch (shape_) {
      case Shape::CELL: cell(); break;
      case Shape::WIDE: wide(); break;
      case Shape::BLOCK: block(); break;
      case Shape::STANDING: standing(); break;
      case Shape::PAGE: w_ * 100 > h_ * 105 ? lying_page() : standing_page(); break;
    }
    table_.again();
  }

  // ---- What there is to say
  std::string text(const char *key) const { return plugin_->text(key); }
  std::string with_time(const char *key, int minute) const { return tessera::fill(plugin_->text(key), "time", time_text(minute)); }
  std::string cups(int n) const { return tessera::format(plugin_->text("cups"), n); }
  std::string yesterday() const { return std::to_string(YESTERDAY) + " " + cups(YESTERDAY); }
  int last() const { return AT[std::max(0, count_ - 1)]; }
  // When the last one was, or yesterday's first, in as many words as fit.
  std::string when(Font font, int room) const {
    if (!count_) return longest({with_time("first", YESTERDAY_FIRST)}, font, room);
    return longest({with_time("last", last()), with_time("last_short", last()), with_time("last_least", last())}, font, room);
  }
  // How that is beside yesterday.
  std::string against(Font font, int room) const {
    const std::string all = tessera::fill(plugin_->text("yesterday_all"), "cups", yesterday());
    if (!count_) return longest({all}, font, room);
    const int more = count_ - YESTERDAY;
    return longest({more == 0 ? text("same") : tessera::format(plugin_->text(more > 0 ? "more" : "fewer"), std::abs(more)), all}, font, room);
  }
  // The first of these that fits; nothing when none does.
  static std::string longest(std::initializer_list<std::string> said, Font font, int room) {
    for (const auto &s : said)
      if (ui::text_width(s, font) <= room) return s;
    return "";
  }

  // ---- The parts every shape is made of
  static lv_obj_t *set(lv_obj_t *label, const std::string &words, Font font) {
    ui::set_font(label, font);
    ui::set_text(label, words);
    ui::show(label, !words.empty());
    return label;
  }
  lv_obj_t *say(int i, const std::string &words, Font font) { return set(quiet_[i], words, font); }

  void name(int room) {
    const std::string whole = roomy::plain(given_name_);
    ui::set_text(name_, ui::text_width(whole, name_font_) <= room ? whole : text("name_short"));
    ui::put(name_, 0, 0, room);
  }
  int name_width() const { return ui::text_width(roomy::plain(given_name_), name_font_) + 1; }

  // The hero: how many, or that there was none yet, as large as this room takes. Then stand it on a foot, or hang it under a top.
  void fit_hero(int room, int high, int lines = 1) {
    ui::show(number_, count_ > 0);
    none_.away();
    if (!count_) {
      // Where memory and not the room sets their size, two lines are no larger than one.
      const std::string words = text("none");
      if (Headline::cap(words, room, high, 1) >= Headline::cap(words, room, high, lines)) lines = 1;
      return none_.fit(words, room, high, lines);
    }
    const std::string number = std::to_string(count_);
    std::string unit = cups(count_);
    Font face = ui::fit(number, room, high, unit);
    const Font bare = ui::fit(number, room, high);
    if (ui::cap_height(bare) * 2 > ui::cap_height(face) * 3) face = bare, unit = "";  // a number half as large again says more than its unit
    ui::set_value_font(number_, face);
    ui::set_value(number_, number, unit);
    number_h_ = ui::cap_height(face);
  }
  int hero_width() const { return count_ ? lv_obj_get_width(number_) : none_.width(); }
  // Returns the line the hero's words stand on; the tail of a y hangs under that, and stays over `foot`.
  int stand_hero(int foot) { return count_ ? ui::put(number_, 0, foot - number_h_) : none_.put(0, foot - none_.tail() - none_.height()); }
  int hang_hero(int top) { return count_ ? ui::put(number_, 0, top) : none_.put(0, top) + none_.tail(); }

  // The cup of this height, its right edge on the room's.
  void cup(int high, int y) {
    table_.cup.pour(high, count_);
    table_.cup_x = w_ - table_.cup.width();
    table_.cup_y = y;
  }
  // The day: a line with a cup at the hour of each, and the hours under it. Its cups as large as the two nearest stand free of
  // each other, and no larger than `high`. Returns its top.
  int day(int x, int w, int foot, int high, Font font = Font::BODY) {
    const int words = ui::cap_height(font), apart = w * CLOSEST / (DAY_TO - DAY_FROM);
    table_.small.pour(std::min(high, std::max(ui::mm(4), apart * 100 / 116)), 1);
    table_.day_x = x, table_.day_w = w;
    table_.day_y = foot - words - ui::mm(1) - ui::px(5) - table_.small.height();
    for (int i = 0; i < HOURS; ++i) {
      const int minute = DAY_FROM + (DAY_TO - DAY_FROM) * i / (HOURS - 1);
      const std::string hour = time_text(minute);
      const int own = ui::text_width(hour, font);
      // Under the middle of a cup of that hour, and never past the line's ends.
      ui::put(say(FIRST_HOUR + i, hour, font), std::clamp(table_.at(minute) + table_.small.height() / 2 - own / 2, x, x + w - own), foot - words);
    }
    return table_.day_y;
  }
  // What a person asks next, on columns: a quiet word over its answer.
  void facts(int x, int w, int y, Font quiet, Font strong) {
    struct Fact { const char *what; std::string said; };
    const Fact after[] = {{"last_one", time_text(last())}, {"first_today", time_text(AT[0])}, {"yesterday", yesterday()}};
    const Fact before[] = {{"yesterday", yesterday()}, {"first_one", time_text(YESTERDAY_FIRST)}};
    for (int i = 0; i < (count_ ? 3 : 2); ++i) {
      const Fact &f = count_ ? after[i] : before[i];
      const int foot = ui::put(say(1 + i, text(f.what), quiet), x + w * i / 3, y);
      ui::put(set(fact_[i], f.said, strong), x + w * i / 3, foot + ui::mm(1) + ui::px(5));
    }
  }
  static int facts_height(Font quiet, Font strong) { return ui::cap_height(quiet) + ui::mm(1) + ui::px(5) + ui::cap_height(strong); }

  // ---- The shapes
  int head() const { return ui::cap_height(Font::BODY) + ui::px(roomy(h_) ? 9 : 5); }  // the name of a low tile, and the air under it

  void cell() {
    // The cup gives way a little when the line under the number then fits.
    int d = std::min(h_, Cup::most());
    const int line = ui::text_width(count_ ? with_time("last_least", last()) : with_time("first", YESTERDAY_FIRST), Font::BODY);
    if (const int smaller = Cup::fitting(w_ - ui::mm(2) - line, d); roomy(h_) && smaller >= d * 84 / 100) d = smaller;
    cup(d, (h_ - d) / 2);
    const int room = w_ - table_.cup.width() - ui::mm(2);
    name(room);
    const std::string said = roomy(h_) ? when(Font::BODY, room) : "";
    ui::put(say(0, said, Font::BODY), 0, ui::FOOT);
    const int foot = said.empty() ? 0 : under_hero(h_);
    fit_hero(room, h_ - head() - foot);
    stand_hero(h_ - foot);
  }

  void wide() {
    const bool with_day = w_ * 10 >= h_ * 66 && w_ >= ui::mm(90);  // only where the day's hours stand free of each other
    const int d = std::min(h_, Cup::most());
    cup(d, (h_ - d) / 2);
    const int side = w_ - table_.cup.width() - ui::mm(2), room = w_ * (with_day ? 26 : 36) / 100, x = w_ * (with_day ? 30 : 41) / 100;
    name(room);
    const int line = under_hero(h_);
    int foot = line;
    if (count_ && !with_day) {  // where the number gets a size larger without a line under it, that says more
      const auto size = [&](int high) { return ui::cap_height(ui::fit(std::to_string(count_), room, high)); };
      if (size(h_ - head()) * 10 > size(h_ - head() - foot) * 12) foot = 0;
    }
    if (foot) ui::put(say(0, against(Font::BODY, room), Font::BODY), 0, ui::FOOT);
    fit_hero(room, h_ - head() - foot);
    const int stands = stand_hero(h_ - foot);
    if (with_day && count_) return void(day(x, side - x - ui::mm(3), h_, std::min(h_ * 54 / 100, ui::mm(9))));
    // The second question, on the lines the words at the left stand on: when the last one was, or yesterday's first. Quieter
    // than the number, for it is the second thing.
    ui::put(say(1, text(count_ ? "last_one" : "first_one"), Font::BODY), x, 0);
    const std::string at = time_text(count_ ? last() : YESTERDAY_FIRST);
    const bool fits = ui::text_width(at, Font::HEADLINE) <= side - x && ui::cap_height(Font::HEADLINE) <= h_ - head() - line;
    const Font face = fits ? Font::HEADLINE : Font::BODY_LARGE;
    ui::put(set(fact_[0], at, face), x, (count_ ? h_ - line : stands) - ui::cap_height(face));
    if (line && count_) ui::put(say(2, longest({with_time("began", AT[0])}, Font::BODY, side - x), Font::BODY), x, ui::FOOT);
  }

  void block() {
    const Font small = w_ >= ui::mm(40) ? Font::BODY_LARGE : Font::BODY;
    const int line = ui::cap_height(small), title = ui::cap_height(Font::TITLE);
    // The cup as high as the tile; or, where its width stops it, with a line of words over the whole width under it.
    int d = std::min({h_, Cup::most(), w_ * 57 / 100}), y = 0;
    bool line_under = d < h_;
    if (line_under) d = std::min(d, h_ - line - ui::px(5));
    // A name that runs into it keeps the head to itself, and the cup the foot.
    if (name_width() > w_ - Cup::width_of(d) - ui::mm(1)) d = std::min(d, h_ - title - ui::px(6)), y = h_ - d, line_under = false;
    // On a small board an empty cup gives way to the words: its memory for their large letters, and in a narrow tile its width.
    if (!count_ && !ui::pictures()) {
      const int less = Cup::fitting(w_ * 42 / 100, std::min(d, Cup::most() * 88 / 100));
      if (y) y += d - less;
      d = less;
    }
    cup(d, y);
    const int side = w_ - table_.cup.width() - ui::mm(2);
    name(y ? w_ : side);
    if (side >= ui::mm(60) && !y) return along(side);

    Font words = small;
    std::string left = when(words, side), right;
    if (left.empty()) left = when(words = Font::BODY, side);
    if (line_under) beside_each_other(small, left, right, words);
    if (!left.empty()) ui::put(say(0, left, words), 0, ui::FOOT);
    if (!right.empty()) ui::put(say(1, right, words), w_ - ui::text_width(right, words), ui::FOOT);
    const int foot = left.empty() ? h_ : h_ - line - ui::mm(2) - ui::px(2);
    fit_hero(side, foot - title - ui::mm(2), 3);
    stand_hero(foot);
  }
  // Two sentences on one line: the longest pair that stands free, in smaller letters if it must. Without one, the first alone.
  void beside_each_other(Font large, std::string &left, std::string &right, Font &font) const {
    const int free = w_ - ui::mm(3);
    left = when(font = large, w_);
    for (Font f : {large, Font::BODY}) {
      const std::string longer = when(f, w_), shorter = when(f, ui::text_width(longer, f) - 1);
      for (const auto &words : {longer, shorter}) {
        const std::string other = words.empty() ? "" : against(f, free - ui::text_width(words, f));
        if (!other.empty()) return void((left = words, right = other, font = f));
      }
    }
  }
  // A long tile: beside the cup the number with what a person asks next, and the day under them.
  void along(int side) {
    const Font quiet = w_ >= ui::mm(120) ? Font::BODY_LARGE : Font::BODY;
    const int foot = day(0, side, h_, ui::mm(7), quiet) - ui::mm(3), from = side * (count_ ? 39 : 46) / 100;
    fit_hero(from - ui::mm(3), foot - ui::cap_height(Font::TITLE) - ui::mm(3));
    const int stands = stand_hero(foot);
    facts(from, side - from, stands - facts_height(quiet, Font::BODY_LARGE), quiet, Font::BODY_LARGE);
  }

  void standing() {
    const bool tall = h_ * 10 > w_ * 15;
    name(w_);
    const int line = ui::cap_height(Font::BODY), top = ui::cap_height(Font::TITLE) + ui::mm(2) + ui::px(6), widest = Cup::fitting(w_, h_);
    lv_obj_t *said = say(0, when(Font::BODY, w_), Font::BODY);
    if (tall) {  // the words together, and the cup has the foot
      const int lines = 2 * line + ui::mm(3) + ui::px(6);
      fit_hero(w_, std::clamp(h_ - widest * 80 / 100 - top - lines - ui::mm(4), h_ * 16 / 100, h_ * 36 / 100));
      int y = ui::put(said, 0, hang_hero(top) + ui::mm(2) + ui::px(2));
      if (count_) y = ui::put(say(1, against(Font::BODY, w_), Font::BODY), 0, y + ui::mm(1) + ui::px(4));
      const int d = std::min(widest, h_ - y - ui::mm(2));
      cup(d, h_ - d);
    } else {  // the last line on the foot, and the cup between the two
      ui::put(said, 0, ui::FOOT);
      const int foot = h_ - line - ui::mm(1);
      if (count_ && corners(top, foot)) return;
      fit_hero(w_, h_ * 25 / 100);
      const int y = hang_hero(top) + ui::mm(2);
      cup(std::min(widest, foot - y), y);
    }
    table_.cup_x = (w_ - table_.cup.width()) / 2;
  }
  // The number twice as large in one corner and the cup in the other, free of it. False where no cup of a fair size stays free.
  bool corners(int top, int foot) {
    const std::string number = std::to_string(count_);
    for (int high = h_ * 46 / 100; high >= h_ * 24 / 100; high -= 2) {
      const Font face = ui::fit(number, w_, high);
      if (ui::cap_height(face) > high) return false;
      const int d = free_of(ui::value_width(number, "", face), top + ui::cap_height(face), foot, foot - top, ui::mm(2));
      if (d <= w_ / 2) continue;
      none_.away();
      ui::show(number_, true);
      ui::set_value_font(number_, face);
      ui::set_value(number_, number);
      ui::put(number_, 0, top);
      cup(d, foot - d);
      return true;
    }
    return false;
  }
  // The highest cup in the right corner on this foot whose round edge stays `air` away from words that end at `right`, `under`.
  int free_of(int right, int under, int foot, int most, int air) const {
    int d = Cup::fitting(w_, most);
    const auto touches = [&] {  // the words' corner nearest to the cup's middle, seen from the cup
      return Cup::away(d, std::min(right - (w_ - Cup::width_of(d)), d / 2), std::min(under - (foot - d), d / 2)) < air;
    };
    while (d > 1 && touches()) --d;
    return d;
  }

  void lying_page() {
    const bool vast = w_ >= ui::mm(120);
    const Font strong = vast ? Font::HEADLINE : Font::BODY_LARGE, quiet = vast ? Font::BODY_LARGE : Font::BODY;
    const int title = ui::cap_height(Font::TITLE), below = day(0, w_, h_, ui::mm(8), quiet) - ui::mm(4);
    const int d = Cup::fitting(w_ * 54 / 100, below);
    cup(d, (below - d) / 2);
    const int side = w_ - table_.cup.width() - ui::mm(4);
    name(side);
    if (side >= ui::mm(50) && below >= ui::mm(50)) {
      const int note = facts_height(quiet, strong);
      fit_hero(side, below - title - note - ui::cap_height(strong) - ui::mm(20), 2);
      const int y = hang_hero(title + ui::mm(vast ? 6 : 4));
      ui::put(say(0, count_ ? against(strong, side) : "", strong), 0, y + ui::mm(4));
      return facts(0, side, below - note, quiet, strong);
    }
    // The number on two sentences, and they on the foot of the words.
    int foot = below;
    if (const std::string more = count_ ? against(Font::BODY, side) : ""; !more.empty()) {
      foot -= ui::cap_height(Font::BODY);
      ui::put(say(1, more, Font::BODY), 0, foot);
      foot -= ui::mm(1) + ui::px(5);
    }
    Font face = strong;
    std::string said = when(face, side);
    if (said.empty()) said = when(face = Font::BODY, side);
    if (said.empty()) said = against(face, side);
    foot -= ui::cap_height(face);
    ui::put(say(0, said, face), 0, foot);
    fit_hero(side, foot - title - ui::mm(5), 2);
    stand_hero(foot - ui::mm(2) - ui::px(2));
  }
  // The number in its corner, and the cup as large as it stands free of it.
  void standing_page() {
    const int title = ui::cap_height(Font::TITLE), below = day(0, w_, h_, ui::mm(8)) - ui::mm(4);
    name(w_);
    fit_hero(w_ * 80 / 100, h_ * 17 / 100);
    const int under = hang_hero(title + ui::mm(4)), top = below - facts_height(Font::BODY, Font::BODY_LARGE), foot = top - ui::mm(3);
    const int d = free_of(hero_width(), under, foot, foot - title - ui::mm(2), ui::mm(3));
    cup(d, foot - d);
    facts(0, w_, top, Font::BODY, Font::BODY_LARGE);
  }

  static constexpr int HOURS = 5, FIRST_HOUR = 4;
  const tessera::Plugin *plugin_;
  lv_obj_t *name_{}, *number_{}, *quiet_[FIRST_HOUR + HOURS]{}, *fact_[3]{};
  tessera::Text given_name_;
  Font name_font_ = Font::BODY;
  Shape shape_ = Shape::CELL;
  int w_ = 0, h_ = 0, count_ = CUPS, number_h_ = 0;
  Table table_;
  Headline none_;
};

}  // namespace

void CoffeeCount::setup() {
  add_tile("today", [this]() { return new Coffee(this); });
}

}  // namespace esphome::coffee_count
