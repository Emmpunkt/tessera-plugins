// How is my plant? The plant itself: it stands up and flowers while it is well, and hangs its leaves over its pot when it is
// thirsty. The thing is the picture, so the word only says what you saw.
//
// From data to drawing: the one number `water` (per cent of the soil) is how far every leaf hangs, how high the blue stands
// in the pot, the colour of the card, the word, and the days until its next drink. on_state() reads it, lay() places
// everything for this size. Worth taking over: lily.h (a living thing worked out from one number), canvas.h (many tones in
// one mask) and lay(), which gives each shape of tile a layout of its own.
#include "plant_mood.h"
#include "plant.h"

namespace esphome::plant_mood {
namespace {

// What a sensor in the pot would say. Made up here: preview.yaml or a fetch that sends these names replaces it.
struct Care {
  int water = 62, light = 6, room = 21;  // per cent, hours a day, degrees
  static constexpr int DRY = 26, A_DAY = 9;  // it asks for water under this, and drinks this much of it in a day
  bool thirsty() const { return water < DRY; }
  int days() const { return std::max(0, (water - DRY) / A_DAY); }
  bool operator==(const Care &) const = default;
};

class MoodTile : public tessera::Tile {
 public:
  explicit MoodTile(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width;
    h_ = c.height;
    parent_ = c.parent;
    shape_ = shape_of(w_, h_, c.full);
    vast_ = shape_ == Shape::PAGE && w_ >= ui::mm(120);
    small_ = vast_ ? Font::HEADLINE : shape_ == Shape::PAGE ? Font::BODY_LARGE : Font::BODY;
    plant_.make(parent_);
    plant_.place(0, 0, w_, h_);
    const bool flat = shape_ == Shape::CELL || shape_ == Shape::WIDE;
    name_ = say(flat ? Font::BODY : Font::TITLE, flat ? theme::SLATE : theme::INK);
    ui::set_text(name_, c.name && *c.name ? c.name : text("name"));
    hero_.make(parent_);
    line_ = say(small_);
    if (shape_ == Shape::WIDE && !roomy(h_)) next_ = say(Font::BODY), when_ = say(Font::TITLE, theme::INK);
    if (shape_ == Shape::PAGE)
      for (Fact &f : fact_) f = {say(vast_ ? Font::BODY_LARGE : Font::BODY), ui::value(parent_, vast_ ? Font::DIGITS : Font::HEADLINE)};
  }

  void on_state(JsonObjectConst data) override {
    const Care made_up, now{data["water"] | made_up.water, data["light"] | made_up.light, data["room"] | made_up.room};
    if (laid_ && now == care_) return;
    care_ = now;
    laid_ = true;
    colour();
    lay();
  }
  void on_theme() override {
    colour();
    plant_.again();
    hero_.again();
  }

 private:
  const char *text(const char *key) const { return plugin_->text(key); }
  lv_obj_t *say(Font font, theme::Role role = theme::SLATE) { return ui::label(parent_, font, role); }
  void colour() {
    const auto card = care_.thirsty() ? tessera::CardColor::ORANGE : tessera::CardColor::GREEN;
    ui::set_card_color(card);
    plant_.ground = ui::card_color(card);
  }

  const char *word() const { return text(care_.thirsty() ? "thirsty" : "happy"); }
  std::string in_days(const char *key) const { return tessera::fill(text(key), "days", tessera::format(text("days"), care_.days())); }
  std::string until() const { return care_.thirsty() ? std::string(text("water_now")) : in_days("water_in"); }

  // A plant is as high as it is wide: a tile that is wider than that has its words beside it, another one over it.
  void lay() {
    plant_.drop();
    ui::show(line_, false);
    const bool beside = shape_ == Shape::BLOCK && w_ * 100 > h_ * 135;
    if (shape_ == Shape::PAGE) page();
    else if (beside && care_.thirsty()) hanging();
    else if (beside || shape_ == Shape::CELL || shape_ == Shape::WIDE) row(beside);
    else upright();
  }

  // Words at the left, the plant at the right from the top to the foot.
  void row(bool tall) {
    const bool wide = shape_ == Shape::WIDE, low = !roomy(h_);
    // On one low row of the smallest screen the core takes two pixels of the card's margin for the drawing; words stay out.
    const int edge = low ? 2 : 0, foot = h_ - edge, small = ui::cap_height(Font::BODY);
    const int d = wide ? std::min(h_ * 2, w_ * 48 / 100) : std::min(h_ * 5 / 4, w_ * (tall ? 52 : 44) / 100);
    const int room = wide && low ? w_ * 34 / 100 : w_ - d - ui::mm(1);
    plant_.grow(w_ - d, 0, d, h_, care_.water / 100.0f, Plant::RIGHT);
    const int free = foot - ui::put(name_, 0, edge, room) - ui::px(low ? 6 : 9);
    // The last line, in the most words that stand whole; without it the pot still says it.
    std::string last = until();
    if (!care_.thirsty() && ui::text_width(last, Font::BODY) > room) last = in_days("dry_in");
    if (!low && ui::text_width(last, Font::BODY) <= room) {
      hero_.fit(word(), room, std::min(free - small - ui::px(6), h_ * (tall ? 40 : 68) / 100));
      hero_.put(0, foot - small - ui::px(6) - std::max(hero_.tail(), ui::mm(1)) - hero_.rise());
      line(last, ui::FOOT, room);
    } else {
      hero_.fit(word(), room, free * 5 / 4);
      hero_.put(0, foot - hero_.rise());
    }
    if (next_) next_drink(edge, foot);
  }
  // On a tile two lines high there is no room for its next drink but beside the word, on the same two lines.
  void next_drink(int top, int foot) {
    const int x = w_ * 37 / 100, room = w_ * 72 / 100 - x;
    const std::string when = care_.thirsty() ? std::string(text("today")) : in_days("in");
    const Font face = ui::text_width(when, Font::HEADLINE) <= room ? Font::HEADLINE : Font::TITLE;
    ui::set_text(next_, text("next_drink"));
    ui::put(next_, x, top, room);
    ui::set_font(when_, face);
    ui::set_text(when_, when);
    ui::put(when_, x, foot - ui::cap_height(face), room);
  }

  // The name, the word and how long still, from the top; where they end.
  int words(int wide, int high) {
    int y = ui::put(name_, 0, 0, w_) + ui::mm(2);
    hero_.fit(word(), w_ * wide / 100, h_ * high / 100);
    y = hero(y);
    // The third line where it leaves the plant more than half of the tile.
    const bool room = h_ >= ui::mm(26) && ui::text_width(until(), Font::BODY) <= w_;
    return room ? line(until(), y + ui::px(6), w_) : y;
  }
  // The word at y; where it ends, the tail of its y counted.
  int hero(int y) {
    hero_.put(0, y);
    return y + hero_.rise() + hero_.tail();
  }
  int line(const std::string &words, int y, int room) {
    ui::show(line_, true);
    ui::set_text(line_, words);
    return ui::put(line_, 0, y, room);
  }

  // Dry, it is low and wide: the words go over it, and its leaves take the room they leave.
  void hanging() {
    const int y = words(62, 25), high = std::max(h_, std::min((h_ - y) * 100 / 47, h_ * 5 / 4));
    plant_.grow(w_ * 32 / 100, h_ - high, w_ * 68 / 100, high, care_.water / 100.0f, Plant::RIGHT);
  }

  // Words over the plant.
  void upright() {
    if (shape_ == Shape::STANDING) {
      const int y = words(88, 18) + ui::mm(3);
      return plant_.grow(0, y, w_, h_ - y, care_.water / 100.0f);
    }
    // Its flower stands beside the words, its leaves under them.
    const int y = words(62, 21), high = std::min(h_, (h_ - y - ui::mm(1)) * 100 / 90);
    plant_.grow(w_ * 6 / 100, h_ - high, w_ * 94 / 100, high, care_.water / 100.0f);
  }

  // The plant as large as the page lets it: beside the words on a page that lies, under them on one that stands.
  void page() {
    const bool lying = w_ * 100 > h_ * 105;
    const int left = lying ? w_ * 45 / 100 : w_, from = w_ * 43 / 100;
    if (lying) plant_.grow(from, 0, w_ - from, h_, care_.water / 100.0f);
    int y = ui::put(name_, 0, 0, left) + ui::mm(3);
    hero_.fit(word(), w_ * (lying ? 42 : 66) / 100, h_ * (lying ? 24 : 12) / 100);
    y = line(until(), hero(y) + ui::mm(1) + ui::px(4), left) + ui::mm(2);
    const int foot = facts(left) - ui::mm(5);
    if (!lying) plant_.grow(0, y, w_, foot - y, care_.water / 100.0f);
  }
  // What it gets, on the foot: a quiet word over a value, on equal columns. Returns where they begin.
  int facts(int wide) {
    const int number[] = {care_.water, care_.light, care_.room};
    const char *const key[] = {"water", "light", "room"}, *const unit[] = {"%", text("hours"), "\u00b0C"};
    const int top = h_ - ui::cap_height(vast_ ? Font::DIGITS : Font::HEADLINE) - ui::mm(vast_ ? 2 : 1) - ui::px(5) -
                    ui::cap_height(vast_ ? Font::BODY_LARGE : Font::BODY);
    for (int i = 0; i < FACTS; ++i) {
      const int x = wide * i / FACTS;
      ui::set_text(fact_[i].name, text(key[i]));
      ui::put(fact_[i].name, x, top);
      ui::set_value(fact_[i].value, std::to_string(number[i]), unit[i]);
      ui::put(fact_[i].value, x, ui::FOOT);
    }
    return top;
  }

  static constexpr int FACTS = 3;
  struct Fact { lv_obj_t *name, *value; };
  const tessera::Plugin *plugin_;
  lv_obj_t *parent_{}, *name_{}, *line_{}, *next_{}, *when_{};
  Fact fact_[FACTS]{};
  int w_ = 0, h_ = 0;
  Shape shape_ = Shape::CELL;
  Font small_ = Font::BODY;
  bool vast_ = false, laid_ = false;
  Care care_;
  Plant plant_;
  BigWord hero_;
};

}  // namespace

void PlantMood::setup() {
  add_tile("mood", [this]() { return new MoodTile(this); });
}

}  // namespace esphome::plant_mood
