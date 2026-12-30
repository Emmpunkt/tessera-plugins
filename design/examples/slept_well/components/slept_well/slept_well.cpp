// How did everybody at home sleep? A letter Z for each of them, side by side as one word on a poster. The letters are the data:
// as wide as the night was long, heavy when nobody woke up, and crumpled, thin and in the other colour when somebody was up
// again and again. So the one to be gentle with at breakfast is seen before a name is read.
//
// Worth taking over: zed.h, a letter that is drawn from numbers; Paper, a card in a colour mixed for each look, whose words live in
// it; widths(), shares of a row in which nobody gets less than their name needs; and lay(), which tries one layout after the
// other and takes the first that fits, instead of asking for a size in cells.
//
//   under    side by side, edge to edge, who under each, and how long where there is height for it
//   beside   a wide low tile: the letters take the whole height, who stands at the foot of each
//   two      a standing tile: two rows on one scale, set out to both edges
//   a cell   no width for the names: one line says who it was not a good night for
//
// A Z much wider than high reads as an N on its side, so no layout makes one.
#include "slept_well.h"
#include "pen.h"
#include "zed.h"

namespace esphome::slept_well {
namespace {

// The whole card in one colour. Its words are its children, so what they stand on is known, 0, 0 is the tile's own corner and
// ui::FOOT its foot; and as it is as large as the card, the tail of a g on the last line hangs in the margin and is not cut off.
class Paper : public Drawing {
 public:
  lv_obj_t *room() const { return obj_; }
  void spread(int h) {
    const Card card = over_card();
    lv_obj_set_style_pad_left(obj_, card.left, 0);
    lv_obj_set_style_pad_top(obj_, card.top, 0);
    lv_obj_set_style_pad_bottom(obj_, card.h - card.top - h, 0);
    lv_obj_set_style_radius(obj_, card.corner, 0);
    lv_obj_set_style_bg_opa(obj_, LV_OPA_COVER, 0);
  }
  void colour(lv_color_t c) { lv_obj_set_style_bg_color(obj_, c, 0); }

 protected:
  void paint(const Pen &) override {}
};

class Slept : public tessera::Tile {
 public:
  explicit Slept(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width, h_ = c.height;
    paper_.make(c.parent);
    paper_.spread(h_);
    for (Person &p : people_) {
      p.zed.make(paper_.room());
      for (auto &l : p.words) l = ui::label(paper_.room(), Font::BODY);
    }
    line_ = ui::label(paper_.room(), Font::BODY);
    const bool large = w_ >= ui::mm(110) && h_ >= ui::mm(60), page = h_ >= ui::mm(48);
    name_ = large || (page && h_ > w_) ? Font::HEADLINE : page ? Font::BODY_LARGE : Font::BODY;
    small_ = name_ == Font::HEADLINE ? Font::BODY_LARGE : Font::BODY;
    gap_ = std::max(ui::mm(1) + ui::px(2), w_ * 2 / 100);
    near_ = ui::mm(1) + ui::px(large ? 10 : 4);
    under_ = std::max(ui::mm(1) + ui::px(4), h_ * 3 / 100);
  }
  void on_state(JsonObjectConst data) override {
    n_ = 0;
    for (JsonObjectConst p : data["people"].as<JsonArrayConst>()) {
      if (n_ == MOST) break;
      people_[n_].name = p["name"] | "";
      people_[n_].minutes = p["minutes"] | 0;
      people_[n_++].woke = p["woke"] | 0;
    }
    colours();
    lay();
  }
  void on_theme() override { colours(); }

 private:
  static constexpr int MOST = 6;
  struct Person {
    tessera::Text name;
    int minutes = 0, woke = 0, wide = 0;
    Zed zed;
    lv_obj_t *words[3]{};  // who, how long, how
  };

  // ---- colours ----
  // Lavender with aubergine letters, at night the other way about; and one full yellow for the morning all slept well.
  void colours() {
    const lv_color_t violet = lv_color_mix(ui::pigment(Hue::PURPLE), ui::pigment(Hue::INDIGO), 128), white = ui::color(theme::PRESET_INK_LIGHT),
                     black = lv_color_darken(violet, 255), deep = lv_color_mix(violet, black, 104);
    lv_color_t paper = lv_color_mix(violet, white, 84), ink = deep, bad = lv_color_mix(ui::pigment(Hue::RED), ui::pigment(Hue::ORANGE), 170);
    if (n_ && !how_many_bad()) paper = ui::pigment(Hue::YELLOW);
    else if (lv_color_luminance(ui::color(theme::INK)) > 128)
      paper = lv_color_mix(violet, black, 58), ink = lv_color_mix(violet, white, 96), bad = ui::hue(Hue::ORANGE);
    paper_.colour(paper);
    for (Person &p : people_) {
      p.zed.ink(p.woke >= Zed::BAD ? bad : ink);
      for (auto *l : p.words) lv_obj_set_style_text_color(l, ink, 0);
    }
    lv_obj_set_style_text_color(line_, ink, 0);
  }

  // ---- words ----
  int how_many_bad() const {
    return std::count_if(people_, people_ + n_, [](const Person &p) { return p.woke >= Zed::BAD; });
  }
  // A text of translations/ with {a} and {b} filled in.
  std::string filled(const char *key, const std::string &a, const std::string &b = "") const {
    std::string s = plugin_->text(key);
    if (const size_t at = s.find("{a}"); at != std::string::npos) s.replace(at, 3, a);
    if (const size_t at = s.find("{b}"); at != std::string::npos) s.replace(at, 3, b);
    return s;
  }
  std::string how_long(const Person &p) const {
    const int m = (p.minutes + 5) / 10 * 10;  // nobody knows it to the minute
    return filled(m % 60 ? "hours_minutes" : "hours", std::to_string(m / 60), std::to_string(m % 60));
  }
  std::string how(const Person &p) const {
    if (p.woke) return tessera::format(plugin_->text("woke"), p.woke);
    return plugin_->text(p.minutes >= 540 ? "slept_in" : p.minutes >= 480 ? "log" : "through");
  }
  std::string who_not() const {
    const int bad = how_many_bad();
    if (!bad) return plugin_->text("everybody");
    if (bad == n_) return plugin_->text("nobody");
    std::string who[2];
    for (int i = 0, k = 0; i < n_ && k < 2; ++i)
      if (people_[i].woke >= Zed::BAD) who[k++] = people_[i].name.c_str();
    if (bad > 2) return tessera::format(plugin_->text("not_many"), bad);
    return filled(bad == 1 ? "all_but" : "not_two", who[0], who[1]);
  }

  // ---- layout ----
  void lay() {
    for (int i = 0; i < MOST; ++i) {
      people_[i].zed.show(i < n_ || (!n_ && i < NONE));
      for (auto *l : people_[i].words) ui::show(l, false);
    }
    ui::show(line_, false);
    if (!n_) return none();

    const int rows = h_ * 100 > w_ * 105 && n_ > 2 ? 2 : 1, per = (n_ + rows - 1) / rows;
    const int between = rows > 1 ? std::max(ui::mm(2) + ui::px(4), h_ * 5 / 100) : 0, high = (h_ - between * (rows - 1)) / rows;
    const bool names = widths(rows, per, h_ >= ui::mm(15));
    int widest = 0;
    for (int i = 0; i < n_; ++i) widest = std::max(widest, people_[i].wide);

    // Under the letters: who, and as much more as leaves them higher than they are wide. What the words take comes off the letters,
    // so the last line always stands on the foot.
    int letter = high - under_ - ui::cap_height(name_), lines = names;
    if (rows == 1 && names && too_wide(widest, letter) && beside()) return;
    const int line = near_ + ui::cap_height(small_);
    if (names && high >= ui::mm(24) && fits(&Slept::how_long) && !too_wide(widest, letter - line)) lines = 2, letter -= line;
    if (lines == 2 && h_ >= ui::mm(48) && fits(&Slept::how) && !too_wide(widest, letter - line)) lines = 3, letter -= line;
    for (int i = 0, x = 0; i < n_; ++i) {
      Person &p = people_[i];
      const int column = i % per, top = i / per * (high + between);
      if (!column) x = 0;
      if (rows > 1 && column == per - 1) x = w_ - p.wide;  // set out to both edges, as print is
      stand(p, x, top, letter);
      const int y = top + letter + under_;
      if (lines > 0) say(p.words[0], p.name.c_str(), name_, x, y, p.wide);
      if (lines > 1) say(p.words[1], how_long(p), small_, x, y + ui::cap_height(name_) + near_, p.wide);
      if (lines > 2) say(p.words[2], how(p), small_, x, y + ui::cap_height(name_) + near_ + line, p.wide);
      x += p.wide + gap_;
    }
    if (!names) say(line_, who_not(), name_, 0, ui::FOOT, w_);
  }

  // Each letter's width: its hours, on one scale for all rows. With `stretch` a short night still gets the width of its name, and the
  // others give that up between them. Whether every name fits.
  bool widths(int rows, int per, bool stretch) {
    int most = 1, spare = 0, lacking = 0;
    for (int row = 0; row < rows; ++row) {
      int all = 0;
      for (int i = row * per; i < std::min(n_, (row + 1) * per); ++i) all += minutes(people_[i]);
      most = std::max(most, all);
    }
    for (int i = 0; i < n_; ++i) {
      Person &p = people_[i];
      p.wide = (w_ - gap_ * (per - 1)) * minutes(p) / most;
      const int over = p.wide - name_width(p);
      (over < 0 ? lacking : spare) += std::abs(over);
    }
    if (!lacking) return true;
    if (!stretch || lacking > spare) return false;
    for (int i = 0; i < n_; ++i) {
      Person &p = people_[i];
      p.wide = name_width(p) + std::max(0, p.wide - name_width(p)) * (spare - lacking) / std::max(1, spare);
    }
    return true;
  }

  // The letters over the whole height, who at the foot of each; what is left goes between them.
  bool beside() {
    const int near = ui::mm(1), gap = ui::mm(2) + ui::px(2);
    int words = 0, all = 0, longest = 0;
    for (int i = 0; i < n_; ++i) {
      words += name_width(people_[i]) + near, all += minutes(people_[i]);
      longest = std::max(longest, minutes(people_[i]));
    }
    const int room = w_ - words - gap * (n_ - 1);
    if (room < n_ * ui::mm(3)) return false;
    const float minute = std::min(room / float(all), h_ * 1.1f / longest);
    const int air = (w_ - words - int(all * minute)) / std::max(1, n_ - 1);
    for (int i = 0, x = 0; i < n_; ++i) {
      Person &p = people_[i];
      p.wide = int(minutes(p) * minute);
      if (i == n_ - 1) x = w_ - p.wide - near - name_width(p);
      stand(p, x, 0, h_);
      say(p.words[0], p.name.c_str(), name_, x + p.wide + near, ui::FOOT, name_width(p));
      x += p.wide + near + name_width(p) + air;
    }
    return true;
  }

  // No night yet: the letters are there and nothing is in them.
  void none() {
    const std::string text = plugin_->text("none");
    const int cap = ui::cap_height(name_), words = ui::text_width(text, name_);
    const bool flat = h_ < ui::mm(26) && w_ > 4 * h_;  // then the words stand beside them, as the names do
    const int room = flat ? w_ - words - ui::mm(4) : w_, high = flat ? h_ : h_ - cap - under_;
    const int wide = std::min((room - (NONE - 1) * gap_) / NONE, high * 11 / 10), step = flat ? wide + gap_ : (w_ - wide) / (NONE - 1);
    if (std::min(wide, high) < ui::mm(6)) {  // too small for a letter with an inside: then the words, large
      for (Person &p : people_) p.zed.show(false);
      Font large = name_;
      for (Font f : {Font::HEADLINE, Font::BODY_LARGE})
        if (ui::text_width(text, f) <= w_ && ui::cap_height(f) <= h_) { large = f; break; }
      return say(line_, text, large, 0, (h_ - ui::cap_height(large)) / 2, w_);
    }
    for (int i = 0; i < NONE; ++i) {
      people_[i].zed.place(i * step, 0, wide, high);
      people_[i].zed.fit(wide, high, 0, true);
    }
    say(line_, text, name_, flat ? w_ - words - 1 : 0, ui::FOOT, words);
  }
  static constexpr int NONE = 4;

  static void stand(Person &p, int x, int y, int high) {
    p.zed.place(x, y, p.wide, high);
    p.zed.fit(p.wide, high, p.woke);
  }
  static void say(lv_obj_t *label, const std::string &text, Font font, int x, int y, int w) {
    ui::show(label, true);
    ui::set_font(label, font);
    ui::set_text(label, text);
    ui::put(label, x, y, w + 1);
  }
  static bool too_wide(int wide, int high) { return wide * 10 > high * 13; }
  static int minutes(const Person &p) { return std::max(120, p.minutes); }  // a shorter night would be no letter any more
  int name_width(const Person &p) const { return ui::text_width(p.name.c_str(), name_) + 1; }
  bool fits(std::string (Slept::*words)(const Person &) const) const {
    return std::all_of(people_, people_ + n_, [&](const Person &p) { return ui::text_width((this->*words)(p), small_) <= p.wide; });
  }

  const tessera::Plugin *plugin_;
  int w_ = 0, h_ = 0, n_ = 0;
  int gap_ = 0, near_ = 0, under_ = 0;  // between two letters, between two lines of words, from the letters to the words
  Font name_ = Font::BODY, small_ = Font::BODY;
  Paper paper_;
  Person people_[MOST];
  lv_obj_t *line_{};
};

}  // namespace

void SleptWell::setup() {
  add_tile("slept", [this]() { return new Slept(this); });
}

}  // namespace esphome::slept_well
