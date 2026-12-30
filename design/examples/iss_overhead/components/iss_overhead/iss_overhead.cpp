// How far is the space station from my house, right now? The number, and the picture that proves it: the globe at night with
// the house on its edge and the station on its way round, as far apart as they are. When it comes over the house the camera
// is down at the horizon, and the number makes way for what to do: Look up.
//
// From data to drawing: on_state() has where the station is, flight.h carries it on from there, camera.h finds where the
// globe hangs under the words, scene.h works out what is seen of it, and night.h paints that. The words are laid first: they
// tell the camera what room they leave.
//
// Worth taking over: camera.h (a picture that gives way to the words instead of a place for every size), Falloff in scene.h
// (light that fades without a gradient), and on_tick(), which writes the number every second and draws the picture only when
// it would look different.
#include "iss_overhead.h"
#include "flight.h"
#include "night.h"

namespace esphome::iss_overhead {
namespace {

// Made up: a house in the middle of the Netherlands, and the station over the Bay of Bengal. preview.yaml has another.
constexpr float HOUSE[] = {52.09f, 5.12f}, STATION[] = {15.5f, 87.5f};
constexpr int CREW = 7, SPEED = 27600;  // people, km/h

class Overhead : public tessera::Tile {
 public:
  explicit Overhead(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width;
    h_ = c.height;
    shape_ = shape_of(w_, h_, c.full);
    flat_ = shape_ == Shape::CELL || shape_ == Shape::WIDE;
    page_ = shape_ == Shape::PAGE;
    huge_ = page_ && w_ >= ui::mm(120);
    lying_ = w_ * 100 > h_ * 105;
    small_ = huge_ ? Font::HEADLINE : page_ || (!flat_ && w_ >= ui::mm(40)) ? Font::BODY_LARGE : Font::BODY;
    ui::set_card_color(tessera::CardColor::INSTRUMENT);

    // The sky is the whole card, to its edges; the words keep to the room inside its margin.
    night_.make(c.parent);
    const Drawing::Card card = night_.over_card();
    left_ = card.left, top_ = card.top;
    Scene &s = night_.scene;
    s.w = card.w, s.h = card.h, s.corner = card.corner;
    s.mm = ui::mm(100) / 100.0f;

    name_ = ui::label(c.parent, flat_ ? Font::BODY : Font::TITLE, flat_ ? theme::MUTED : theme::INK);
    ui::set_text(name_, c.name && *c.name ? c.name : text("name"));
    number_ = ui::value(c.parent, Font::VALUE);
    look_.make(c.parent, theme::INK, theme::INSTRUMENT_INK);
    for (auto &l : line_) l = ui::label(c.parent, small_, theme::MUTED);
    fact_font_ = huge_ ? Font::BODY_LARGE : Font::BODY;
    facts_ = page_ ? (w_ >= ui::mm(110) ? 4 : ui::pictures() ? 3 : 2) : shape_ == Shape::WIDE ? 1 : 0;
    for (int i = 0; i < facts_; ++i) {
      fact_[i] = ui::label(c.parent, fact_font_, theme::MUTED);
      said_[i] = ui::label(c.parent, page_ ? small_ : Font::HEADLINE);
    }
  }

  void on_state(JsonObjectConst data) override {
    start_ = Flight::from(on_map(HOUSE[0], HOUSE[1]), data["lat"] | STATION[0], data["lon"] | STATION[1], data["north"] | false);
    since_ = 0;
    now_ = start_;
    lay();
  }
  void on_tick(uint32_t epoch) override {
    if (!epoch || !laid_) return;
    if (!since_) since_ = epoch;
    now_ = start_.after(epoch - since_);
    // The distance runs on every second. The picture is worked out again only once the station has moved far enough to see.
    if (now_.passing() != passing_ || far() != was_far_ || dot(now_.at, drawn_) < 0.9925f) return lay();
    if (!passing_) ui::set_value(number_, distance(), text("km"));
    if (epoch % 60) return;
    // The minutes only ever get fewer until the next lay(), so the words keep their place.
    const std::string left = wait(now_.minutes());
    if (facts_) ui::set_text(said_[0], left);
    else if (!flat_) ui::set_text(line_[1], tessera::fill(text(passing_ ? "gone_in" : "comes_in"), "time", left));
  }
  void on_theme() override { night_.again(), look_.again(); }

 private:
  // The words.
  const char *text(const char *key) const { return plugin_->text(key); }
  std::string thousands(int n) const {
    std::string s = std::to_string(n);
    if (s.size() > 3) s.insert(s.size() - 3, text("thousands"));
    return s;
  }
  std::string distance() const { return thousands(int(std::lround(now_.distance()))); }
  std::string wait(int minutes) const {
    if (minutes < 60) return tessera::format(text("minutes"), std::max(1, minutes));
    return tessera::fill(tessera::format(text("hours"), minutes / 60).c_str(), "m", std::to_string(minutes % 60));
  }
  bool overhead() const { return now_.high() > 65; }  // higher than a person says a side of the sky for
  std::string where() const {
    static const char *const SIDE[] = {"north", "northeast", "east", "southeast", "south", "southwest", "west", "northwest"};
    return overhead() ? text("above") : tessera::fill(text(now_.high() > 35 ? "high" : "low"), "side", text(SIDE[now_.side()]));
  }
  // The line under the number: what it is over, or where to look; shorter where that does not fit, or nothing.
  std::string under(Font font, int room) const {
    std::string place = text(now_.over());
    const std::string over = tessera::fill(text("over"), "place", place);
    if (place[0] >= 'a' && place[0] <= 'z') place[0] -= 'a' - 'A';  // it starts the line
    const std::string said[] = {passing_ ? where() : over, passing_ ? text(flat_ && overhead() ? "above_short" : "passing") : place};
    for (const std::string &s : said)
      if (ui::text_width(s, font) <= room) return s;
    return "";
  }
  static int say(lv_obj_t *l, const std::string &s, Font font, int y) {
    ui::show(l, !s.empty());
    ui::set_font(l, font);
    ui::set_text(l, s);
    return s.empty() ? y : ui::put(l, 0, y, ui::text_width(s, font) + 1);
  }

  void lay() {
    passing_ = now_.passing();
    was_far_ = far();
    drawn_ = now_.at;
    Scene &s = night_.scene;
    s.home = now_.home, s.iss = now_.at, s.way = now_.way;
    s.left = left_, s.top = top_, s.right = left_ + w_, s.foot = top_ + h_;
    s.dark_foot = 0;
    night_.drop();
    night_.words.clear();
    night_.plough = {};
    ui::show(number_, !passing_);
    if (!passing_) look_.away();
    // Over the house the horizon wants the whole width; only a really low tile keeps its words beside it.
    s.beside = flat_ && !(passing_ && h_ >= ui::mm(15));
    if (s.beside) row();
    else tall();
    night_.rise(passing_ ? 5 * 1024 : 0);  // "Look up" is a picture too
    laid_ = true;
  }

  // The hero is the distance, or what to do: its size in this room first, then its place. hero() returns where it ends.
  void fit(int room, int high) {
    if (passing_) return look_.fit(text("look_up"), room, high);
    hero_ = ui::fit(widest(), room, high, text("km"));
    ui::set_value_font(number_, hero_);
    ui::set_value(number_, distance(), text("km"));
  }
  int hero(int y) {
    if (!passing_) return ui::put(number_, 0, y);
    look_.put(0, y);
    return y + look_.height();
  }
  int hero_height() const { return passing_ ? look_.height() : ui::cap_height(hero_); }
  int hero_width() const { return passing_ ? look_.width() : ui::value_width(distance(), text("km"), hero_); }
  // What the number's size is chosen by, so that it does not jump: the longest there is, and on a page, where size is
  // everything, the longest of as many digits as it has now.
  bool far() const { return now_.distance() >= 9999.5f; }
  std::string widest() const { return thousands(page_ && !far() ? 8888 : 12888); }

  // A cell, and a wide one: the words at the left, the globe right of them, as high as the tile.
  void row() {
    const bool wide = shape_ == Shape::WIDE;
    const int head = ui::cap_height(Font::BODY), room = w_ * (wide ? 36 : 58) / 100;
    const std::string line = roomy(h_) ? under(Font::BODY, wide ? room : w_ * 66 / 100) : "";
    const int foot = h_ - (line.empty() ? 0 : under_hero(h_)), high = foot - head - ui::px(wide ? 13 : 8);
    ui::put(name_, 0, 0, room);
    ui::show(line_[1], false);
    say(line_[0], line, Font::BODY, ui::FOOT);
    fit(room, high);
    hero(foot - hero_height());
    int words = std::max({hero_width(), ui::text_width(lv_label_get_text(name_), Font::BODY), ui::text_width(line, Font::BODY)});
    if (wide) words = next(w_ * 42 / 100, w_ * 25 / 100, foot, high);
    night_.words.push_back({0, 0, left_ + words, night_.scene.h});

    Scene &s = night_.scene;
    s.words_x = left_ + words;
    s.words_y = s.h;
    // Little room beside the words: the station stands at the top and the globe runs off the card, as tall as the tile.
    s.lean = roomy(h_) && s.w - s.words_x < s.h ? -26 : 0;
    if (s.lean) s.words_x += ui::mm(1);  // it stands tall beside the last line: a little more air
    two_beside();
  }
  // When it comes over the house, between the two; returns where that ends.
  int next(int x, int room, int foot, int high) {
    const std::string left = wait(now_.minutes());
    Font face = Font::BODY;
    for (Font f : {Font::BODY_LARGE, Font::HEADLINE, Font::VALUE})
      if (ui::text_width(left, f) <= room && ui::cap_height(f) <= high) face = f;
    ui::set_text(fact_[0], text(passing_ ? "gone" : "comes"));
    ui::put(fact_[0], x, 0, room);
    ui::set_font(said_[0], face);
    ui::set_text(said_[0], left);
    ui::put(said_[0], x, foot - ui::cap_height(face), room);
    return x + room;
  }
  // The station and the house where the globe is seen whole, beside the words.
  void two_beside() {
    Scene &s = night_.scene;
    const float side = std::min(s.h * 0.31f, (s.w - s.words_x) * 0.29f);
    s.station = std::max<float>(ui::px(15), side);
    s.house = std::max<float>(ui::px(8), side * 0.46f);
  }

  // Every other size: the words at the top left, the globe under them, and on a page the facts at the foot.
  void tall() {
    Scene &s = night_.scene;
    // Without the memory for a wide earth a page that lies shows the whole globe, right of the words.
    const bool standing = shape_ == Shape::STANDING, narrow = w_ < ui::mm(40), aside = page_ && lying_ && !ui::pictures() && !passing_;
    ui::put(name_, 0, 0, w_ * (narrow ? 100 : 60) / 100);
    // A page has the largest number of all, at the 10-inch in a third of its width; beside a whole globe it keeps to its half.
    const int room = narrow ? 96 : !page_ || passing_ || aside ? 58 : huge_ ? 46 : 96;
    const int high = standing ? 15 : !page_ ? (flat_ ? 30 : 24) : !lying_ ? 14 : huge_ ? 25 : 27;
    fit(w_ * room / 100, h_ * high / 100);
    const int number = hero(ui::cap_height(flat_ ? Font::BODY : Font::TITLE) + ui::mm(page_ ? 3 : 2) + ui::px(2));
    const int y = lines(number, w_ * (narrow ? 100 : page_ && lying_ ? 62 : 80) / 100);

    s.lean = standing ? 10 : page_ && lying_ && !huge_ ? 12 : 20;
    const float side = std::min<float>(s.w * 0.9f, s.h);
    s.station = side * (passing_ ? 0.25f : standing ? 0.24f : 0.185f);
    s.house = std::max<float>(ui::mm(2), side * (passing_ ? 0.085f : 0.05f));
    if (page_) facts(aside ? w_ * 60 / 100 : w_);
    if (aside) {
      s.beside = true;
      s.words_x = std::max(s.words_x, float(left_ + w_ * 56 / 100));
      s.words_y = s.h;
      s.lean = 0;
      s.dark_foot = 0;
      s.foot = top_ + h_;
      two_beside();
    }
    // The Plough over the horizon, under the words, where the sky is wide enough for it.
    if (!passing_ || s.w < ui::mm(40)) return;
    const int from = top_ + y + ui::mm(3), to = int(s.foot - s.dark_foot - s.h * 0.2f), tall = std::min(to - from, s.w * 20 / 100);
    if (tall >= ui::mm(6)) night_.plough = {left_ + ui::mm(2), from + (to - from - tall) / 2, tall * 2, tall};
  }
  // The two lines under the number, as far as the globe keeps its room. Returns where the words end.
  int lines(int number, int room) {
    const int cap = ui::cap_height(small_), gap = ui::mm(2) + ui::px(huge_ ? 6 : 3);
    int y = number;
    if (!passing_) y += std::max(0, ui::cap_height(hero_) * 17 / 100 - (page_ ? 0 : ui::px(6)));  // the comma of a large number hangs under it
    std::string one = under(small_, room), two;
    if (y + gap + cap > h_ * (passing_ ? 84 : 60) / 100) one.clear();
    // The second not where the facts at the foot say it.
    if (!page_ && y + 2 * (gap + cap) <= h_ * 56 / 100) two = tessera::fill(text(passing_ ? "gone_in" : "comes_in"), "time", wait(now_.minutes()));
    if (ui::text_width(two, small_) > room) two.clear();
    int end = say(line_[0], one, small_, y + gap);
    end = say(line_[1], two, small_, end + gap - ui::px(1));
    if (one.empty() && two.empty()) end = y;  // nothing under the number: the globe comes up to it

    const int wide = std::max({hero_width(), ui::text_width(one, small_), ui::text_width(two, small_)});
    night_.words.push_back({left_, 0, wide, top_ + end});
    night_.scene.words_x = left_ + wide;
    night_.scene.words_y = top_ + end;
    return end;
  }

  // At the foot, on the dark of the globe: a quiet word over what there is to know.
  void facts(int wide) {
    const std::string km = std::string(" ") + text("km"), crew = tessera::format(text("people"), CREW), speed = tessera::fill(text("speed_is"), "n", thousands(SPEED));
    const std::string what[] = {text(passing_ ? "gone" : "comes"), text(passing_ ? "distance" : "aboard"), text("speed"), text("height")};
    const std::string is[] = {wait(now_.minutes()), passing_ ? distance() + km : crew, speed, thousands(int(HEIGHT)) + km};
    const int each = wide / facts_, room = each - ui::mm(1);
    Font face = small_;
    for (int i = 0; i < facts_; ++i)
      if (ui::text_width(is[i], face) > room) face = Font::BODY;
    const int value = ui::cap_height(face), up = value + ui::mm(1) + ui::px(4) + ui::cap_height(fact_font_);
    for (int i = 0; i < facts_; ++i) {
      ui::set_font(said_[i], face);
      ui::set_text(fact_[i], what[i]);
      ui::set_text(said_[i], is[i]);
      ui::put(fact_[i], wide * i / facts_, h_ - up, room);
      ui::put(said_[i], wide * i / facts_, h_ - value, room);
    }
    Scene &s = night_.scene;
    s.dark_foot = s.h - top_ - h_ + up + ui::mm(2) + ui::px(2);
    s.foot -= up + ui::mm(4);
    night_.words.push_back({0, int(s.h - s.dark_foot), s.w, int(s.dark_foot)});
  }

  const tessera::Plugin *plugin_;
  lv_obj_t *name_{}, *number_{}, *line_[2]{}, *fact_[4]{}, *said_[4]{};
  int w_ = 0, h_ = 0, left_ = 0, top_ = 0, facts_ = 0;
  Shape shape_ = Shape::CELL;
  bool flat_ = false, page_ = false, huge_ = false, lying_ = false;
  Font small_ = Font::BODY, fact_font_ = Font::BODY, hero_ = Font::VALUE;
  Flight start_, now_;
  uint32_t since_ = 0;                                 // when the tile first knew the time
  bool laid_ = false, passing_ = false, was_far_ = false;  // what the picture on the glass shows
  V drawn_;
  Night night_;
  BigWord look_;
};

}  // namespace

void IssOverhead::setup() {
  add_tile("station", [this]() { return new Overhead(this); });
}

}  // namespace esphome::iss_overhead
