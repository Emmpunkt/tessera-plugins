// When do I get up? Somebody at a desk sinks as the minutes go by, until their head lies on it: "Stand up in 18 min", "Time to
// stand up", "Sit again in 4 min", "Tap when you sit down". The name and the hero are one sentence, and a tap says you did it.
//
// How the data becomes the drawing: the share of the time that has passed is how far they have sunk (Figure::set) and how far
// the floor is filled; the state gives the hue, and turns the whole card orange for the one moment it is about.
//
//   flat      a cell or two: the sentence at the left, who sits at the right
//   block     about as wide as high: the same over two cells of height, on a floor that fills
//   standing  higher than wide: the sentence over who sits
//   page      the floor is today, from the first time you sat down until now
//
// Worth taking over: the figure (outline.h, person.h), the number that gets a step larger by its unit (hero.h), and paint():
// one function that says everything the tile knows, in words, before any layout is chosen.
#include "stand_up.h"
#include "hero.h"
#include "today.h"
#include "esphome/core/hal.h"

namespace esphome::stand_up {
namespace {

class DeskTile : public tessera::Tile {
 public:
  explicit DeskTile(StandUp *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width;
    h_ = c.height;
    shape_ = shape_of(w_, h_, c.full);
    if (shape_ == Shape::PAGE && h_ < ui::mm(40)) shape_ = Shape::BLOCK;  // the whole page of a 2.8-inch screen
    big_ = shape_ == Shape::PAGE && w_ >= ui::mm(120);
    quiet_ = big_ ? Font::HEADLINE : (flat() ? h_ >= ui::mm(17) : std::max(w_, h_) >= ui::mm(40)) ? Font::BODY_LARGE : Font::BODY;
    // What is made first lies under what comes after it.
    figure_.make(c.parent);
    if (!flat()) today_.make(c.parent);
    if (!flat() && shape_ != Shape::PAGE) floor_ = ui::level(c.parent, Hue::INDIGO);
    name_ = ui::label(c.parent, Font::BODY);
    hero_.make(c.parent, quiet_);
    for (auto &l : line_) l = ui::label(c.parent, quiet_, theme::MUTED);
    if (shape_ == Shape::WIDE || shape_ == Shape::PAGE) {
      fact_ = ui::value(c.parent, Font::VALUE);
      caption_ = ui::label(c.parent, quiet_, theme::MUTED);
    }
  }

  // The tile needs no data. Only an example of preview.yaml has some, a day that has been, and that tile keeps a desk of its own.
  void on_state(JsonObjectConst data) override {
    JsonArrayConst day = data["day"];
    if (days_) return;
    shown_ = State(data["state"] | 0);
    for (JsonVariantConst m : day)
      if (days_ < int(std::size(day_))) day_[days_++] = m | 0;
  }
  void on_tick(uint32_t epoch) override {
    const uint32_t now = millis();
    plugin_->seen(now);
    if (days_ && !example_) example_.reset(new Desk), example_->example(shown_, day_, days_, now, epoch);
    if (example_) example_->tick(now, epoch);
    paint(now, epoch);
  }
  void on_theme() override { paint(millis(), tessera::epoch()); }
  void on_tap() override {
    const uint32_t now = millis(), epoch = tessera::epoch();
    desk().tap(now, epoch);
    paint(now, epoch);
  }

 private:
  // What the tile says now. Each layout takes what it has room for.
  struct Say {
    State state;
    int minutes = 0;                 // the hero, when it is a number,
    const char *words = nullptr;     // and when it is not
    std::string under;               // the line that goes on from the number: "min, at 05:33"
    std::string line, brief, more;   // the first quiet line, the same for little room, and a second one
    std::string fact, unit, caption; // the one fact beside the question
  };

  Desk &desk() { return example_ ? *example_ : plugin_->desk(); }
  bool flat() const { return shape_ == Shape::CELL || shape_ == Shape::WIDE; }
  const char *text(const char *key) const { return plugin_->text(key); }
  std::string with(const char *key, long n) const { return tessera::format(text(key), n); }

  Say say(uint32_t now, uint32_t epoch) {
    static const char *const STRETCH[] = {"reach_up", "lean_left", "lean_right", "open_arms"};
    const Desk &d = desk();
    const int been = d.been(now);
    const auto clock = [&](const char *key) {
      return epoch ? tessera::fill(text(key), "time", tessera::clock_text(epoch + d.left_ms(now) / 1000)) : std::string();
    };
    Say s{d.state()};
    s.minutes = d.left(now);
    s.under = clock("min_at");
    switch (s.state) {
      case State::AWAY:
        s.words = text("sit_down"), s.line = with("after", d.sit_minutes()), s.brief = with("every", d.sit_minutes());
        break;
      case State::SITTING:
        s.line = with("sitting_for", been), s.brief = s.more = clock("at");
        break;
      case State::DUE:
        s.words = text("stand_up"), s.line = text("tap_up"), s.brief = text("tap_up_short");
        break;
      case State::STANDING:
        s.line = text(STRETCH[been % POSES]), s.more = with("ups", d.ups());
    }
    if (!fact_) return s;
    // Beside the hero there is room for one fact: how long already, or how often they got up, which on a page is what the line on
    // the floor shows. The quiet line then says when.
    if (shape_ == Shape::WIDE && s.state == State::SITTING) s.fact = std::to_string(been), s.unit = text("min"), s.caption = text("sitting");
    else if (d.count() && (shape_ == Shape::PAGE || s.state == State::STANDING)) s.fact = std::to_string(d.ups()), s.unit = with("times", d.ups()), s.caption = text("up_today");
    if (s.state == State::SITTING) s.line = s.brief;
    return s;
  }

  void paint(uint32_t now, uint32_t epoch) {
    static const char *const NAME[] = {"tap_when", "stand_in", "time_to", "sit_in"};
    const Desk &d = desk();
    const Say s = say(now, epoch);
    ui::set_card_color(s.state == State::DUE ? tessera::CardColor::ORANGE : tessera::CardColor::NONE);
    const theme::Role quiet = s.state == State::DUE ? theme::SLATE : theme::MUTED;  // grey is weak on the orange card
    title_ = text(NAME[int(s.state)]);
    for (auto *l : line_) ui::set_color(l, quiet);
    used_[0] = used_[1] = false;
    if (fact_) {
      ui::show(fact_, !s.fact.empty());
      ui::show(caption_, !s.fact.empty());
      ui::set_value(fact_, s.fact, s.unit);
      ui::set_text(caption_, s.caption);
      ui::set_color(caption_, quiet);
    }
    // Straight at the first minute, nearly down at the last. The rest of the way is the moment itself.
    figure_.set(s.state, s.state == State::DUE ? 1 : d.share(now) * 0.9f, d.been(now) % POSES);

    if (flat()) flat_tile(s, quiet);
    else if (shape_ == Shape::BLOCK) block(s);
    else if (shape_ == Shape::STANDING) standing(s);
    else page(s, epoch);
    for (int i : {0, 1}) ui::show(line_[i], used_[i]);
  }

  // ---- The layouts

  void flat_tile(const Say &s, theme::Role quiet) {
    const bool wide = shape_ == Shape::WIDE, half = !wide && (h_ < ui::mm(14) || w_ * 10 < h_ * 26);
    // In one cell words want the room more than the figure does.
    const int across = std::min(Figure::width_at(h_, s.state, half), w_ * (s.words && roomy(h_) && !wide ? 30 : 46) / 100);
    const int tall = std::min(h_, Figure::height_at(across, s.state, half) + 1);
    figure_.put(w_ - across, h_ - tall, across, tall, half);
    const int room = s.fact.empty() ? w_ - across - ui::mm(wide ? 4 : 2) : w_ * 36 / 100;
    const Font head = h_ >= ui::mm(14) && ui::text_width(title_, Font::TITLE) <= room ? Font::TITLE : Font::BODY;
    set_name(head, head == Font::TITLE ? theme::INK : quiet, room);
    if (roomy(h_) && quiet_line(0, {s.line, s.brief, s.more}, room)) ui::put(line_[0], 0, ui::FOOT, room);
    const int top = ui::cap_height(head) + ui::px(8), foot = h_ - (roomy(h_) ? ui::cap_height(quiet_) + ui::mm(1) + ui::px(4) : 0);
    set_hero(s, room, foot - top, 1);
    hero_.put(0, foot - hero_.height());
    if (s.fact.empty()) return;
    const int x = w_ * 41 / 100, left = w_ - across - x;
    ui::set_font(caption_, head);
    ui::put(caption_, x, 0, left - ui::mm(2));
    const Font face = ui::fit(s.fact, left - ui::mm(3), std::max(hero_.height(), ui::cap_height(Font::TITLE)) + 1, s.unit);
    ui::set_value_font(fact_, face);
    ui::put(fact_, x, foot - ui::cap_height(face));
  }

  void block(const Say &s) {
    const bool narrow = w_ < ui::mm(30), low = h_ < ui::mm(30);  // a low tile keeps less air, so its hero is no smaller for it
    const int ground = lay_floor(s), head = ui::cap_height(Font::TITLE), air = ui::mm(low ? 1 : 2), y = head + air + ui::px(3);
    set_name(Font::TITLE, theme::INK, w_);
    // Who sits is as high as the tile, or as what is under the name where the two would meet.
    const auto across = [&](State state, int tall) { return std::min(Figure::width_at(tall, state, narrow), w_ * 56 / 100); };
    int tall = ground;
    if (ui::text_width(title_, Font::TITLE) + ui::mm(1) > w_ - across(s.state, tall)) tall -= head + ui::mm(1) + ui::px(3);
    const int wide = across(s.state, tall);
    const int high = std::min(tall, Figure::height_at(wide, s.state, narrow) + 1);
    figure_.put(w_ - wide, ground - high, wide, high, narrow);
    const int left = w_ - wide - ui::mm(narrow ? 1 : low ? 2 : 3), line = ui::cap_height(quiet_);
    if (s.words) set_hero(s, left, ground - y - (narrow ? ui::mm(1) : line + 2 * air + ui::px(4)), 3);
    // A number is built the same way whoever stands beside it: in the room there is beside somebody at the desk.
    else set_hero(s, w_ - std::max(wide, across(State::SITTING, tall)), h_ * (narrow ? 36 : 46) / 100, 1);
    const int foot = hero_.put(0, y);
    // On the floor as many quiet lines as there is room for, the first one first. The line under the number may have said when.
    const bool said = s.state == State::SITTING && hero_.told();
    const std::string brief = said ? "" : s.brief, more = said ? "" : s.more;
    int at = ground - air - line;
    if (at < foot + air) return;
    const int up = at - line - ui::mm(1) - ui::px(5);
    if (up >= foot + ui::mm(3) && !s.line.empty() && ui::text_width(s.line, quiet_) <= left && quiet_line(1, {more}, left)) {
      ui::put(line_[1], 0, at, left);
      at = up;
    }
    if (quiet_line(0, {s.line, brief, more}, left)) ui::put(line_[0], 0, at, left);
  }

  void standing(const Say &s) {
    const int ground = lay_floor(s);
    const bool roomy = h_ >= ui::mm(40) && !s.words;
    set_name(Font::TITLE, theme::INK, w_);
    set_hero(s, w_, h_ * (roomy ? 46 : 22) / 100, 1);
    int y = hero_.put(0, ui::cap_height(Font::TITLE) + ui::mm(2) + ui::px(2));
    // Who sits is worth more than a line about it, unless the line says what to do.
    if (s.words && quiet_line(0, {s.line, s.brief}, w_)) y = ui::put(line_[0], 0, y + ui::mm(2), w_);
    figure_under(y + ui::mm(roomy ? 1 : 3), ground, s.state);
  }

  // The floor is today. What it is about stands on it, or under it on a page that stands.
  void page(const Say &s, uint32_t epoch) {
    const bool lying = w_ * 100 > h_ * 105, over = !lying || s.words, fact = !s.fact.empty();
    const Font head = big_ ? Font::HEADLINE : Font::TITLE;
    const int thick = std::max(ui::px(9), ui::mm(big_ ? 3 : 2));
    int floor = h_ - thick;
    if (!lying && fact) {
      const int y = h_ - ui::cap_height(Font::VALUE), wide = ui::value_width(s.fact, s.unit, Font::VALUE);
      ui::set_value_font(fact_, Font::VALUE);
      ui::put(fact_, w_ - wide, y);
      ui::put(caption_, 0, ui::FOOT, w_ - wide - ui::mm(2));
      floor = y - ui::mm(3) - thick;
    }
    today_.set(&desk(), epoch, paints_of(s.state), 0, floor, w_, thick);
    const int ground = floor - ui::px(3);
    set_name(head, theme::INK, w_);
    // A number stands beside them. Words are the moment itself: across the whole page, with who sits under them.
    const int seat = std::min(Figure::width_at(ground, State::SITTING, false), w_ * 56 / 100), left = lying ? w_ - seat - ui::mm(6) : w_;
    if (!over) {
      const int across = std::min(Figure::width_at(ground, s.state, false), seat), tall = std::min(ground, Figure::height_at(across, s.state, false));
      figure_.put(w_ - across, ground - tall, across, tall, false);
    }
    // A number may come closer: the head and the chair keep off the left edge of the drawing.
    set_hero(s, over ? w_ : left + ui::mm(5), lying ? ground * (over ? 27 : 33) / 100 : h_ * 15 / 100, 1);
    const int foot = hero_.put(0, ui::cap_height(head) + ui::mm(3));
    int y = foot;
    if (quiet_line(0, {s.line, s.brief}, left)) y = ui::put(line_[0], 0, y + ui::mm(3), left);
    if (over) figure_under((lying ? foot : y) + ui::mm(3), ground, s.state);
    if (!lying || !fact) return;
    const Font face = ui::fit("44", left * 80 / 100, ui::mm(10), s.unit);
    const int at = ground - ui::mm(5) - ui::cap_height(quiet_);
    ui::put(caption_, 0, at, left);
    ui::set_value_font(fact_, face);
    ui::put(fact_, 0, at - ui::mm(2) - ui::px(2) - ui::cap_height(face));
  }

  // ---- What they share

  void set_name(Font font, theme::Role role, int width) {
    // "Sit again in" is long for one cell of a small screen.
    const bool tight = desk().state() == State::STANDING && ui::text_width(title_, font) > width;
    ui::set_text(name_, tight ? text("sit_in_short") : title_);
    ui::set_font(name_, font);
    ui::set_color(name_, role);
    ui::put(name_, 0, 0, width);
  }
  void set_hero(const Say &s, int w, int h, int lines) {
    if (s.words) hero_.words(s.words, w, h, lines);
    else hero_.minutes(s.minutes, text("min"), w, h, shape_ == Shape::BLOCK ? s.under : "");
  }
  // The first of these that fits; a line is never cut with dots.
  bool quiet_line(int i, std::initializer_list<std::string> forms, int width) {
    for (const auto &form : forms)
      if (!form.empty() && ui::text_width(form, quiet_) <= width) {
        ui::set_text(line_[i], form);
        return used_[i] = true;
      }
    return false;
  }
  // As large as it goes between these two heights, at the right edge.
  void figure_under(int top, int ground, State state) {
    const int tall = std::min({int((ground - top) / Figure::seen(state)), Figure::height_at(w_, state, false), ground});
    const int across = std::min(w_, Figure::width_at(tall, state, false) + 1);
    figure_.put(w_ - across, ground - tall, across, tall, false);
  }
  // A floor that fills as the time runs; with nobody there it is only a floor. Returns where they stand.
  int lay_floor(const Say &s) {
    const int thick = std::max(ui::px(6), ui::mm(1)), y = h_ - thick;
    const bool away = s.state == State::AWAY;
    ui::show(floor_, !away);
    today_.show(away);
    if (away) today_.set(nullptr, 0, paints_of(s.state), 0, y, w_, thick);
    lv_obj_set_pos(floor_, 0, y);
    lv_obj_set_size(floor_, w_, thick);
    ui::set_color(floor_, s.state == State::DUE ? Hue::ORANGE : s.state == State::STANDING ? Hue::GREEN : Hue::INDIGO);
    ui::set_level(floor_, desk().share(millis()));
    return y - ui::px(2);
  }

  StandUp *plugin_;
  int w_ = 0, h_ = 0;
  Shape shape_ = Shape::CELL;
  bool big_ = false;
  Font quiet_ = Font::BODY;
  Figure figure_;
  Today today_;
  Hero hero_;
  lv_obj_t *name_{}, *floor_{}, *line_[2]{}, *fact_{}, *caption_{};
  bool used_[2]{};  // which quiet lines this layout wrote
  std::unique_ptr<Desk> example_;
  const char *title_ = "";  // the name line, before it is made to fit
  State shown_ = State::AWAY;
  int day_[32]{}, days_ = 0;
};

}  // namespace

tessera::Tile *make_tile(StandUp *plugin) { return new DeskTile(plugin); }

}  // namespace esphome::stand_up
