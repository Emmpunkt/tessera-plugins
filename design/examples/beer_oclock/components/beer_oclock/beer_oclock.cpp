// How long until I may have a beer? A mug that fills through the afternoon, and how long is left, as large as it goes.
//
// From data to drawing: `left`, the minutes still to go, becomes the share of the afternoon that is over, and that is how high
// the mug stands filled. One edge tells the time, the top of the foam: it reaches the mark, and on a page the line of each
// hour, at the very minute. When nothing is left the scene changes and not a badge: the foam stands over the rim, the card
// takes the colour of the beer and the number makes way for "Now".
//
// Worth taking over: mug.h (a round thing out of plain rectangles), foam.h (a soft thing as numbers), and here how the number
// and the mug share each size: the mug takes its height first, the number the largest digits that fit beside it.
#include "beer_oclock.h"
#include "mug.h"

namespace esphome::beer_oclock {
namespace {

// Made up, as the whole of this plugin's data is: it is 16:12, and beer o'clock is at five. A real one takes `left` from the
// screen's clock, in on_tick().
constexpr int LEFT = 48;             // minutes still to go
constexpr int POUR = 5 * 60;         // the glass fills from noon: no beer before that counts
constexpr const char *AT = "17:00";
constexpr const char *HOUR[] = {"13:00", "14:00", "15:00", "16:00", AT};
constexpr int HOURS = 5;

class BeerTile : public tessera::Tile {
 public:
  explicit BeerTile(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width;
    h_ = c.height;
    parent_ = c.parent;
    shape_ = shape_of(w_, h_, c.full);
    flat_ = shape_ == Shape::CELL || shape_ == Shape::WIDE;
    const bool vast = shape_ == Shape::PAGE && w_ >= ui::mm(120);
    small_ = vast ? Font::HEADLINE : !flat_ && w_ >= ui::mm(40) ? Font::BODY_LARGE : Font::BODY;
    title_ = flat_ ? Font::BODY : vast ? Font::HEADLINE : Font::TITLE;
    hours_ = vast ? Font::BODY_LARGE : Font::BODY;
    // The compact look gives a low card less room at its top and foot than at its sides; the words keep the sides' margin.
    air_ = std::max(0, int(lv_obj_get_style_space_left(parent_, LV_PART_MAIN) - lv_obj_get_style_space_top(parent_, LV_PART_MAIN)));

    mug_.make(parent_);
    mug_.place(0, 0, w_, h_);
    name_ = say(title_, flat_ ? theme::MUTED : theme::INK);
    ui::set_text(name_, c.name && *c.name ? c.name : text("name"));
    word_.make(parent_);
    count_ = ui::value(parent_, Font::VALUE);
    line_ = say(small_, theme::MUTED);
    if (shape_ == Shape::WIDE) {
      full_ = say(Font::BODY, theme::MUTED);
      at_ = ui::value(parent_, Font::VALUE);
    }
    for (int i = 0; shape_ == Shape::PAGE && i < HOURS; ++i) {
      hour_[i] = say(hours_, i == HOURS - 1 ? theme::INK : theme::MUTED);
      ui::set_text(hour_[i], HOUR[i]);
    }
  }

  void on_state(JsonObjectConst data) override {
    const int left = std::max(0, data["left"] | LEFT);  // preview.yaml shows beer o'clock itself with `left: 0`
    if (left == left_) return;
    left_ = left;
    share_ = 1 - std::min(left, POUR) / float(POUR);
    if (left < 60) snprintf(number_, sizeof(number_), "%d", left);
    else snprintf(number_, sizeof(number_), "%d:%02d", left / 60, left % 60);
    ui::set_card_color(now() ? tessera::CardColor::ORANGE : tessera::CardColor::NONE);
    if (!now()) word_.away();
    ui::show(count_, !now());
    ui::show(line_, false);
    if (flat_) flat();
    else if (shape_ == Shape::STANDING) standing();
    else if (shape_ == Shape::PAGE && w_ * 100 < h_ * 105) page_up();
    else beside();
  }
  void on_theme() override {
    mug_.again();
    word_.again();
  }

 private:
  const char *text(const char *key) const { return plugin_->text(key); }
  lv_obj_t *say(Font font, theme::Role role) { return ui::label(parent_, font, role); }
  int name_width() const { return ui::text_width(lv_label_get_text(name_), title_); }

  bool now() const { return !left_; }
  bool minutes() const { return left_ < 60; }
  const char *unit() const { return now() ? "" : text(minutes() ? "min" : "h"); }
  const char *to_go() const { return text(minutes() ? "min_left" : "hours_left"); }
  // What the number counts, for the line under it: "min until 17:00", or the shorter one where that does not fit or the mark
  // of 17:00 stands beside it anyway.
  std::string counts(int room, bool marked) const {
    if (now()) return text("cheers");
    const std::string until = tessera::fill(text(minutes() ? "min_until" : "hours_until"), "time", AT);
    return !marked && ui::text_width(until, small_) <= room ? until : std::string(to_go());
  }

  // The hero is the screen's own digits, or the word that ends the wait: first its size in this room, which is returned, then
  // its place, which returns the line it stands on.
  int fit(int room, int high, const char *unit = "") {
    if (now()) {
      word_.fit(text("now"), room, high);
      return high_ = word_.rise();
    }
    const Font face = ui::fit(number_, room, high, unit);
    ui::set_value_font(count_, face);
    ui::set_value(count_, number_, unit);
    return high_ = ui::cap_height(face);
  }
  int put(int y) {
    if (now()) word_.put(0, y);
    else ui::put(count_, 0, y);
    return y + high_;
  }
  void line(const std::string &words, int y, int width) {
    ui::set_text(line_, words);
    ui::show(line_, true);
    ui::put(line_, 0, y, width);
  }

  // The highest glass this height holds: at beer o'clock its foam stands over it.
  int mug_most(int high) const { return int(high / (now() ? 1 + Foam::CROWN : 1)); }
  int mug_height(int mug) const { return int(mug * (now() ? 1 + Foam::CROWN : 1)); }

  // One row: the name, the number and what it counts at the left, the mug at the right as high as the tile.
  void flat() {
    const bool wide = shape_ == Shape::WIDE;
    // Unless the name needs some of its width.
    const int across = std::clamp(w_ - name_width() - ui::mm(2), w_ * 34 / 100, w_ * 45 / 100);
    const int mug = std::min(mug_most(h_ - 2 * air_), Mug::high_of(across)), mug_x = w_ - Mug::width_of(mug);
    mug_.stand(mug_x, h_ - air_ - mug, mug, share_);
    const int room = wide ? w_ * 37 / 100 : mug_x - ui::mm(2);
    ui::put(name_, 0, air_, room);
    // Under the number goes a line that says more than its unit does. Without one the unit stands beside it, unless the
    // number gets larger with its unit underneath.
    const int cap = air_ + ui::cap_height(Font::BODY), high = h_ - cap - ui::px(8), low = air_ + under_hero(h_);
    const std::string until = counts(room, false);
    const bool more = now() || (!wide && until != to_go());
    const auto cap_in = [&](int high, const char *unit) { return ui::cap_height(ui::fit(number_, room, high, unit)); };
    const bool under = roomy(h_) && (more || cap_in(high - low, "") > cap_in(high - air_, unit()));
    const int foot = under ? low : air_;
    if (under) line(until, h_ - cap, room);
    fit(room, (now() && !wide ? h_ - cap - ui::mm(2) - ui::px(3) : high) - foot, under ? "" : unit());
    put(h_ - foot - high_);
    if (wide) when(w_ * 42 / 100, mug_x - ui::mm(3), h_ - foot);
  }
  // The second question between the two, on the lines the words at the left stand on: at what time it is full.
  void when(int x, int to, int foot) {
    ui::set_text(full_, text(now() ? "since" : "full_at"));
    ui::put(full_, x, air_);
    const Font face = ui::fit(AT, to - x, high_ * 7 / 10 + 1);  // quieter than how long still
    ui::set_value_font(at_, face);
    ui::set_value(at_, AT);
    ui::put(at_, x, foot - ui::cap_height(face));
  }

  // A block, and a page that lies: the words at the left, the mug at the right, both on the foot.
  void beside() {
    const bool page = shape_ == Shape::PAGE;
    const int head = ui::cap_height(title_), name = name_width();
    const auto mug_in = [&](int wide) {  // as high as the tile where it leaves the name its line, else under it
      const int mug = std::min(mug_most(h_), Mug::high_of(wide));
      return w_ - Mug::width_of(mug) - ui::mm(3) >= name ? mug : std::min(mug, mug_most(h_ - head - ui::mm(2)));
    };
    int mug = mug_in(w_ * (page ? 51 : 58) / 100);
    // A page names the hours beside the glass where that leaves the number a third of its width; else the glass is larger.
    const int scale = ui::text_width(AT, hours_) + ui::mm(2);
    const bool marked = page && !now() && w_ - Mug::width_of(mug) - scale - ui::mm(6) >= w_ * 34 / 100;
    if (page && !marked) mug = mug_in(w_ * 61 / 100);
    // A page higher than its mug gets a slimmer one, up to the name's line.
    float slim = 1;
    if (const int wide = Mug::width_of(mug), high = std::min(mug_most(h_), Mug::high_of(wide, Mug::SLIM)); page && high > mug)
      slim = float(wide) / Mug::width_of(high), mug = high;
    const int x = w_ - Mug::width_of(mug, slim);
    mug_.marks(marked ? HOURS : 0);
    mug_.stand(x, h_ - mug, mug, share_, slim);
    hours(marked, x);
    ui::put(name_, 0, 0, std::min(w_, name + 1));
    // The words, from the foot up.
    const int room = x - (marked ? scale : now() ? int(mug * 0.04f) : 0) - ui::mm(marked ? 6 : h_ < ui::mm(26) ? 2 : 3);
    const int cap = ui::cap_height(small_), gap = h_ < ui::mm(26) ? ui::mm(1) + ui::px(4) : ui::mm(2) + ui::px(3), foot = h_ - cap - gap;
    line(counts(room, marked), h_ - cap, room + 1);
    put(foot - fit(room, foot - head - ui::mm(3)));
  }

  // The glass takes the foot and what it can of the width; the number needs 7 mm over it, and a line where there is more.
  void standing() {
    const int head = ui::put(name_, 0, 0, w_);
    const int mug = std::min(Mug::high_of(now() ? w_ * 96 / 100 : w_), mug_most(h_ - head - ui::mm(3 + 7 + 3)));
    const int foot = h_ - mug_height(mug) - ui::mm(3);
    mug_.stand(w_ - Mug::width_of(mug), h_ - mug, mug, share_);
    if (foot - head >= ui::mm(16)) return over(head, foot, false);
    fit(w_, foot - head - ui::mm(3), unit());
    put(head + ui::mm(3));
  }
  // A page that stands: the same with a line for every hour.
  void page_up() {
    const int head = ui::put(name_, 0, 0, w_), scale = now() ? 0 : ui::text_width(AT, hours_) + ui::mm(2);
    const int mug = std::min(Mug::high_of(w_ - scale), mug_most(h_ * 60 / 100)), x = w_ - Mug::width_of(mug);
    mug_.marks(now() ? 0 : HOURS);
    mug_.stand(x, h_ - mug, mug, share_);
    hours(!now(), x);
    over(head, h_ - mug_height(mug) - ui::mm(6), !now());
  }
  // The number between the name and the mug, as large as that room, and what it counts under it.
  void over(int top, int foot, bool marked) {
    fit(w_ * 86 / 100, foot - top - ui::mm(4) - ui::mm(2) - ui::cap_height(small_));
    line(counts(w_, marked), put(top + ui::mm(4)) + ui::mm(2) + ui::px(2), w_);
  }
  // The hour beside each line in the glass, in the middle of the line's height.
  void hours(bool there, int x) {
    for (int i = 0; i < HOURS && hour_[i]; ++i) {
      ui::show(hour_[i], there);
      if (there) ui::put(hour_[i], x - ui::mm(2) - ui::text_width(HOUR[i], hours_), mug_.surface((i + 1) / float(HOURS)) - ui::cap_height(hours_) / 2);
    }
  }

  const tessera::Plugin *plugin_;
  lv_obj_t *parent_{}, *name_{}, *line_{}, *count_{}, *full_{}, *at_{}, *hour_[HOURS]{};
  int w_ = 0, h_ = 0, left_ = -1, high_ = 0, air_ = 0;  // high_: how high the hero stands
  float share_ = 0;  // of the afternoon that is over
  bool flat_ = false;
  char number_[16]{};
  Shape shape_ = Shape::CELL;
  Font small_ = Font::BODY, title_ = Font::TITLE, hours_ = Font::BODY;
  Mug mug_;
  BigWord word_;
};

}  // namespace

void BeerOclock::setup() {
  add_tile("countdown", [this]() { return new BeerTile(this); });
}

}  // namespace esphome::beer_oclock
