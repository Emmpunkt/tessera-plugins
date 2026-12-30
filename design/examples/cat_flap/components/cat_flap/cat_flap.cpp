// Is the cat in or out? The cat herself, where she is: on her fence in front of the moon, or by day of the sun, or asleep in
// her basket. The card is the night, the day or the warm room, so the answer is there before the word is read.
//
// From data to drawing: `out` and the hour choose one of three places, and with it the card, the light and the ink of every
// word. The times only become words, and on a page the line of her day. on_state() reads them, lay() places everything.
//
// Worth taking over: outline.h (any shape from a few curves), scene.h (a silhouette cut out of the light behind it, with a
// plain form for a board without memory) and lay(), where each shape of tile gives the thing its room first and the word
// what is left.
#include "cat_flap.h"
#include "scene.h"

namespace esphome::cat_flap {
namespace {

// What a flap would tell, in minutes since midnight. Made up here: Miso, out on a night. preview.yaml has two other cats, and
// a real plugin fills this from its flap and takes `now` from the screen's clock.
struct Cat {
  bool out = true;
  int since = 21 * 60 + 10, turns = 23 * 60, now = 21 * 60 + 50;  // turns: when she usually goes the other way
  Trip trips[TRIPS] = {{440, 485}, {760, 850}, {1025, 1105}, {1270, 1310}};

  static Cat from(JsonObjectConst data) {
    Cat c;
    if (data["out"].isNull()) return c;
    c.out = data["out"], c.since = data["since"], c.turns = data["turns"], c.now = data["now"];
    for (int i = 0; i < TRIPS; ++i) c.trips[i] = {data["trips"][i][0] | 0, data["trips"][i][1] | 0};
    return c;
  }
  Place place() const { return !out ? Place::BASKET : now >= 7 * 60 && now < 19 * 60 ? Place::SUN : Place::MOON; }
  int outside() const {
    int all = 0;
    for (const Trip &t : trips) all += t.to - t.from;
    return all;
  }
};

class CatTile : public tessera::Tile {
 public:
  explicit CatTile(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width;
    h_ = c.height;
    parent_ = c.parent;
    shape_ = shape_of(w_, h_, c.full);
    flat_ = shape_ == Shape::CELL || shape_ == Shape::WIDE;
    low_ = shape_ == Shape::PAGE && h_ < ui::mm(40);  // the whole page of a small screen: no room for her day
    vast_ = shape_ == Shape::PAGE && w_ >= ui::mm(120);
    const bool page = shape_ == Shape::PAGE && !low_;
    small_ = vast_ ? Font::HEADLINE : page || (shape_ == Shape::BLOCK && w_ >= ui::mm(40)) ? Font::BODY_LARGE : Font::BODY;

    scene_.make(parent_);
    scene_.place(0, 0, w_, h_);
    title_ = flat_ ? Font::BODY : Font::TITLE;
    name_ = say(title_);
    ui::set_text(name_, c.name && *c.name ? c.name : text("cat"));
    word_.make(parent_);
    lit_.make(parent_, theme::INK, theme::INSTRUMENT_INK);
    since_ = say(small_);
    if (page || shape_ == Shape::WIDE) turns_ = say(small_);
    if (page || low_) by_ = say(small_);
    if (shape_ == Shape::WIDE) at_ = ui::value(parent_, Font::VALUE), in_ = say(Font::BODY);
    if (!page) return;
    outside_ = say(Font::BODY_LARGE);
    spent_ = say(vast_ ? Font::HEADLINE : Font::BODY_LARGE);
    for (int i = 0; i < HOURS; ++i) ui::set_text(hour_[i] = say(vast_ ? Font::BODY_LARGE : Font::BODY), HOUR[i]);
  }

  void on_state(JsonObjectConst data) override {
    cat_ = Cat::from(data);
    colour();
    lay();
  }
  void on_theme() override {
    colour();
    scene_.again();
    hero().again();
  }

 private:
  const char *text(const char *key) const { return plugin_->text(key); }
  std::string timed(const char *key, const std::string &time) const { return tessera::fill(text(key), "time", time); }
  static std::string clock(int minutes) {
    char s[8];
    snprintf(s, sizeof s, "%d:%02d", minutes / 60, minutes % 60);
    return s;
  }
  std::string lasting(int minutes) const {
    const std::string rest = std::to_string(minutes % 60);
    if (minutes < 60) return tessera::fill(text("minutes"), "m", rest);
    return tessera::fill(tessera::fill(text("hours"), "h", std::to_string(minutes / 60)).c_str(), "m", rest);
  }
  lv_obj_t *say(Font font) { return ui::label(parent_, font, theme::INK); }
  static int width(lv_obj_t *label, Font font) { return ui::text_width(lv_label_get_text(label), font); }

  // The card's colour and the ink of every word on it: a night has words of its own, the soft cards of day and home take
  // the darker of the two quiet inks.
  void colour() {
    const Place place = cat_.place();
    const auto card = place == Place::BASKET ? tessera::CardColor::ORANGE : place == Place::SUN ? tessera::CardColor::BLUE : tessera::CardColor::INSTRUMENT;
    ui::set_card_color(card);
    scene_.ground = ui::card_color(card);
    const theme::Role quiet = place == Place::MOON ? theme::MUTED : theme::SLATE;
    for (lv_obj_t *l : {since_, turns_, in_, outside_})
      if (l) ui::set_color(l, quiet);
    for (lv_obj_t *l : hour_)
      if (l) ui::set_color(l, quiet);
    if (flat_) ui::set_color(name_, quiet);
    if (low_) ui::set_color(since_, theme::INK), ui::set_color(by_, quiet);
  }
  // Large letters keep the ink they were made with, so the word of a night is another one.
  BigWord &hero() { return cat_.place() == Place::MOON ? lit_ : word_; }
  void fit(int room, int high) { hero().fit(text(cat_.out ? "out" : "in"), room, high); }
  // On this line; returns its top.
  int stand(int line) {
    hero().put(0, line - hero().rise());
    return line - hero().rise();
  }

  void lay() {
    scene_.clear(cat_.place());
    word_.away(), lit_.away();
    ui::set_text(since_, timed("since", clock(cat_.since)));
    if (turns_) ui::set_text(turns_, text(cat_.out ? "usually_back" : "usually_out"));
    if (by_) ui::set_text(by_, low_ ? timed(cat_.out ? "back_by" : "out_by", clock(cat_.turns)) : timed("by", clock(cat_.turns)));
    if (flat_) row();
    else if (shape_ == Shape::BLOCK) block();
    else if (shape_ == Shape::STANDING) standing();
    else if (low_) low();
    else page();
  }

  // She takes a square of `d` with this corner. Her basket is lower than the moon, so it may be `widest` wide, from the
  // square's right edge.
  void her(int x, int y, int d, int widest) {
    if (cat_.out) scene_.round(x, y, d);
    else if (widest > d) scene_.basket({x + d - widest, y, widest, d});
    else scene_.basket({x, y, d, d}, true);
  }
  static int most(int d) { return std::min(d, int(std::sqrt(float(Scene::most())))); }
  void name_free() { scene_.keep_free({0, 0, width(name_, title_), ui::cap_height(title_)}); }

  // The word and since when at the left, she at the right; on a wide one, when she usually goes the other way between them.
  void row() {
    const bool wide = shape_ == Shape::WIDE;
    const int d = most(std::min(h_, w_ * 45 / 100));
    const int lip = roomy(h_) ? 0 : ui::px(2);  // the lowest cell is given a little less margin over and under it than beside it
    const int room = wide ? w_ * 37 / 100 : w_ - d - ui::mm(2), widest = wide ? d * 13 / 10 : std::min(w_ / 2, w_ - width(since_, Font::BODY) - ui::mm(3));
    ui::put(name_, 0, lip, room);
    her(w_ - d, (h_ - d) / 2, d, widest);
    ui::show(since_, roomy(h_));
    if (roomy(h_)) {
      const std::string both = std::string(lv_label_get_text(since_)) + ", " + timed("back_by", clock(cat_.turns));
      if (!wide && cat_.out && ui::text_width(both, Font::BODY) <= room) ui::set_text(since_, both);
      ui::put(since_, 0, ui::FOOT, room);
    }
    const int foot = h_ - lip - under_hero(h_);
    fit(room, foot - lip - ui::cap_height(Font::BODY) - ui::px(roomy(h_) ? 12 : 8));
    stand(foot);
    if (wide) next(w_ * 41 / 100, lip, foot, w_ - (cat_.out ? d : widest) - ui::mm(4));
  }
  // On the lines the words at the left stand on.
  void next(int x, int top, int foot, int to) {
    ui::put(turns_, x, top, to - x);
    const std::string at = clock(cat_.turns);
    const Font face = ui::fit(at, to - x, hero().height() * 78 / 100);
    ui::set_value_font(at_, face);
    ui::set_value(at_, at);
    ui::put(at_, x, foot - ui::cap_height(face));
    ui::show(in_, roomy(h_));
    ui::set_text(in_, cat_.turns > cat_.now ? timed("in_time", lasting(cat_.turns - cat_.now)) : std::string(text("tomorrow")));
    if (roomy(h_)) ui::put(in_, x, ui::FOOT, to - x);
  }

  // The words on the foot, she at the right from the top to the foot.
  void block() {
    const int line = ui::cap_height(small_), since = width(since_, small_);
    int d = most(std::min(h_, w_ * 58 / 100)), y = (h_ - d) / 2;
    // A narrow one keeps its last line free under her.
    const bool under = since > w_ - d - ui::mm(3);
    if (under) d = std::min(d, h_ - line - ui::mm(1) - ui::px(4)), y = 0;
    const int left = w_ - d - ui::mm(under ? 2 : 3);
    ui::put(name_, 0, 0, left);
    ui::put(since_, 0, ui::FOOT, under ? w_ : left);
    her(w_ - d, y, d, under ? 0 : std::min(w_ * 60 / 100, w_ - since - ui::mm(4)));
    fit(under ? left : left * 92 / 100, h_ * 32 / 100);
    scene_.stars(stand(h_ - line - ui::mm(2) - ui::px(2)) - ui::mm(2));
    name_free();
  }

  // She over the words.
  void standing() {
    ui::put(name_, 0, 0, w_);
    ui::put(since_, 0, ui::FOOT, w_);
    const int high = h_ * 19 / 100, last = h_ - ui::cap_height(Font::BODY) - ui::mm(2), foot = last - high - ui::mm(3);
    const int nx = width(name_, title_), ny = ui::cap_height(title_), least = foot - ny - ui::mm(2);
    if (cat_.out) {
      // As large as it goes over the word, round the name in its corner.
      int d = most(std::min(w_, foot));
      for (; d > least; d -= 2) {
        const float r = d / 2.0f, dx = std::max(0.0f, w_ - r - nx), dy = std::max(0.0f, foot - r - ny), clear = r + ui::mm(2);
        if (dx * dx + dy * dy >= clear * clear) break;
      }
      scene_.round(w_ - d, foot - d, d);
    } else {
      scene_.basket({0, ny + ui::mm(2), w_, least}, true);
    }
    fit(w_ * 80 / 100, high);
    stand(last);
    scene_.stars(last - high - ui::mm(2));
    name_free();
  }

  // The block, and when she usually goes the other way.
  void low() {
    // Where masks are scarce the disc leaves the word its 7 KB of them, or that falls back to the screen's own small letters.
    const int d = std::min({h_, w_ * 50 / 100, ui::pictures() ? h_ : 96}), left = w_ - d - ui::mm(3), line = ui::cap_height(small_);
    ui::put(name_, 0, 0, left);
    ui::put(by_, 0, ui::FOOT, left);
    const int second = h_ - 2 * line - ui::mm(1) - ui::px(4);
    ui::put(since_, 0, second, left);
    her(w_ - d, (h_ - d) / 2, d, std::min(d * 14 / 10, w_ - width(by_, small_) - ui::mm(3)));
    fit(left * 92 / 100, h_ * 36 / 100);
    scene_.stars(stand(second - ui::mm(2) - ui::px(4)) - ui::mm(2));
    name_free();
  }

  // All of it, with her day on the foot.
  void page() {
    const int foot = day() - ui::mm(6);
    ui::put(name_, 0, 0);
    if (w_ * 100 > h_ * 105) lying(foot);
    else upright(foot);
    scene_.stars(foot);
  }
  // The words at the left, she at the right.
  void lying(int foot) {
    const int d = most(std::min(foot, w_ * 56 / 100)), left = w_ - d - ui::mm(5), line = ui::cap_height(small_), note = 2 * line + ui::mm(2);
    const int top = ui::cap_height(title_) + ui::mm(4);
    her(w_ - d, (foot - d) / 2, d, std::min(d * 115 / 100, w_ - width(turns_, small_) - ui::mm(6)));
    fit(left * 90 / 100, std::min(foot * 32 / 100, foot - top - ui::mm(4) - 2 * line - note));
    const int y = ui::put(since_, 0, stands_from(top) + ui::mm(2) + ui::px(4), left);
    ui::put(by_, 0, ui::put(turns_, 0, foot - note, left) + ui::mm(2), left);
    scene_.keep_free({0, 0, std::max(hero().width(), width(since_, small_)), y});
    scene_.keep_free({0, foot - note, width(turns_, small_), note});
    name_free();
  }
  // The words at the top, what comes next beside the large one, and she over the whole width under them.
  void upright(int foot) {
    fit(w_ * 45 / 100, h_ * 15 / 100);
    const int line = stands_from(ui::cap_height(title_) + ui::mm(4)), x = w_ * 56 / 100, gap = ui::mm(2) + ui::px(4);
    ui::put(since_, 0, line + gap);
    ui::put(turns_, x, line - ui::cap_height(small_), w_ - x);
    const int y = ui::put(by_, x, line + gap, w_ - x), from = y + ui::mm(2), room = foot + ui::mm(4) - from, d = most(std::min(w_, room));
    // Her basket is lower than it is wide: the whole width, in the middle of that room.
    if (cat_.out) scene_.round((w_ - d) / 2, from + (room - d) / 2, d);
    else scene_.basket({0, from, w_, (room + std::min(room, int(w_ * BASKET))) / 2}, true);
    scene_.keep_free({0, 0, w_, y});
  }
  // The large word with its top at y; returns the line it stands on.
  int stands_from(int y) {
    hero().put(0, y);
    return y + hero().rise();
  }
  // Her day on the foot: how long she was outside, when, and the hours under it. Returns where it begins.
  int day() {
    const Font hour = vast_ ? Font::BODY_LARGE : Font::BODY, total = vast_ ? Font::HEADLINE : Font::BODY_LARGE;
    for (int i = 0; i < HOURS; ++i) {
      const int own = ui::text_width(HOUR[i], hour);
      ui::put(hour_[i], std::clamp(w_ * i / (HOURS - 1) - own / 2, 0, w_ - own), ui::FOOT);
    }
    const int bar = std::max(ui::px(8), ui::mm(vast_ ? 2 : 1)), y = h_ - ui::cap_height(hour) - ui::mm(2) - ui::px(4) - bar, line = y - ui::mm(3);
    scene_.day({0, y, w_, bar}, cat_.trips, cat_.now);
    ui::set_text(outside_, text("outside_today"));
    ui::put(outside_, 0, line - ui::cap_height(Font::BODY_LARGE));
    ui::set_text(spent_, lasting(cat_.outside()));
    const int own = width(spent_, total);
    ui::put(spent_, w_ - own, line - ui::cap_height(total), own + 1);
    return line - ui::cap_height(total);
  }

  static constexpr int HOURS = 5;
  static constexpr const char *HOUR[HOURS] = {"0:00", "6:00", "12:00", "18:00", "24:00"};
  const tessera::Plugin *plugin_;
  lv_obj_t *parent_{}, *name_{}, *since_{};
  lv_obj_t *turns_{}, *by_{}, *at_{}, *in_{};              // when she usually goes the other way: the words, by when, the time, how long still
  lv_obj_t *outside_{}, *spent_{}, *hour_[HOURS]{};        // her day
  int w_ = 0, h_ = 0;
  Shape shape_ = Shape::CELL;
  bool flat_ = false, low_ = false, vast_ = false;
  Font small_ = Font::BODY, title_ = Font::TITLE;
  Cat cat_;
  Scene scene_;
  BigWord word_, lit_;
};

}  // namespace

void CatFlap::setup() {
  add_tile("cat", [this]() { return new CatTile(this); });
}

}  // namespace esphome::cat_flap
