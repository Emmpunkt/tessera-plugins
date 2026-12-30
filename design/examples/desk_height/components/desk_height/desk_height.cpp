// A desk that goes up and down: how high it stands, huge; what that means ("Standing for 25 min"); a key for each of the two
// heights somebody works at, and a bar whose grip goes to any other one.
//
//   on_state   the desk's height, from a position in percent, from a number, or from a sensor of the real height
//   on_drag    the grip on the bar: the number says where it would go, and only a finger that lets go sends it
//   say()      one title and one line for every state
//   on_message how long somebody stood today, counted from Home Assistant's own statistics of the height
//
// A desk can crush something, so nothing here moves it by accident: a pull counts from half a second and two centimetres, a key
// asks for a second tap, and any touch while it moves stops it.
//
// Worth taking over: HeightBar (height_bar.h), a value, where it goes and its marks in one bar; Desk (desk.h), a thing that takes
// time and may stop halfway; the way DOWN, MOVE, UP and LOST are answered here.
#include "desk_height.h"
#include <ctime>
#include "height_bar.h"
#include "key.h"

namespace esphome::desk_height {
namespace {

constexpr uint32_t HOLD = 500, ASK = 4000;  // a pull is no pull before this; how long a first tap waits for the second one
constexpr float FALLS = 1.5f, LEAST = 2;    // centimetres: a mark takes the grip from this near; less than this is no move
int near() { return ui::mm(1) + ui::px(4); }

class DeskTile : public tessera::Tile {
 public:
  explicit DeskTile(DeskHeight *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width, h_ = c.height, index_ = c.tile;
    entity_ = c.entity;
    sensor_ = c.options["height"] | "";
    low_ = c.options["low"] | 62.0f;
    high_ = std::max(c.options["high"] | 127.0f, low_ + 10);
    inches_ = std::string(c.options["unit"] | "cm") == "in";
    desk_ = entity_.empty() ? nullptr : &plugin_->desk(roomy::plain(entity_));
    number_ = ui::value(c.parent, Font::VALUE);
    title_ = ui::label(c.parent, Font::TITLE);
    line_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    lay(c.parent, (c.columns >= 2 && c.rows >= 2) || c.full);
  }

  void on_state(JsonObjectConst data) override {
    if (desk_) read(data);
    paint();
  }
  void on_tick(uint32_t epoch) override {
    if (desk_) {
      desk_->tick(millis(), epoch);
      plugin_->ask_today(*desk_, roomy::plain(sensor_));
    }
    paint();
  }
  void on_theme() override {
    bar_.again();
    paint();
  }

  void on_drag(const tessera::Drag &d) override {
    using D = tessera::Drag;
    if (!there()) return;
    if (d.phase == D::DOWN) {
      stopping_ = desk_->on_its_way();
      if (stopping_) return stop();  // the moment it is touched, not when the finger lets go
      desk_->seen();
      grabbed_ = millis();
      return;
    }
    if (stopping_) return;
    if (d.phase == D::MOVE) {
      const float to = fallen(std::clamp(desk_->height + (d.from.y - d.at.y) / bar_.px(), low_, high_));
      asked_ = Desk::NONE;
      if (to == held_) return;
      held_ = to;
      click(d, int(std::lround(to)));
      return paint();
    }
    const float to = held_;
    held_ = Desk::NONE;
    if (d.phase == D::UP && !d.moved) return ask(fallen(bar_.at(d.at.y)));
    if (d.phase == D::UP && std::isfinite(to) && millis() - grabbed_ >= HOLD && std::fabs(to - desk_->height) >= LEAST) go(to);
    paint();
  }
  void on_tap() override {
    if (!there()) return;
    if (desk_->on_its_way()) return stop();  // anywhere
    const tessera::Point at = tessera::tap_point();
    if (stacked_ && at.x >= key_x_ - ui::mm(1)) return ask(own(at.y < h_ / 2));  // standing is the upper one
    if (!stacked_ && key_w_ && at.y >= key_y_ - ui::mm(1) && at.x >= key_x_ - ui::mm(1) && at.x <= key_x_ + 2 * key_w_ + ui::mm(3))
      return ask(own(at.x >= key_x_ + key_w_ + ui::mm(1)));
    if (key_w_) return void(tessera::open_card(plugin_->plugin_id(), "heights", roomy::plain(entity_), index_));
    ask(own(!plugin_->upright(desk_->height)));  // without keys the tile is one: to the other height
  }

 private:
  bool there() const { return desk_ && !gone_ && desk_->known(); }
  bool cover() const { return entity_.rfind("cover.", 0) == 0; }
  float own(bool standing) const { return standing ? plugin_->standing() : plugin_->sitting(); }

  void read(JsonObjectConst data) {
    const char *state = data["state"] | "";
    const JsonObjectConst own = data["attributes"], sensor = data["entities"]["height"];
    gone_ = !*state || !strcmp(state, "unavailable") || !strcmp(state, "unknown");
    if (gone_) return;
    float cm = NAN;
    uint32_t updated = 0;
    if (cover()) {
      const float part = own["current_position"] | NAN;
      cm = low_ + (high_ - low_) * part / 100;
    } else {  // a number is where the desk was sent, not where it is: only the sensor knows that
      per_ = centimetres(own["unit_of_measurement"] | "cm");
      if (own["min"].is<float>()) low_ = own["min"].as<float>() * per_;
      if (own["max"].is<float>()) high_ = std::max(own["max"].as<float>() * per_, low_ + 10);
    }
    bar_.range(low_, high_);
    const char *real = sensor["state"] | "";
    char *end;
    const float told = strtof(real, &end);
    if (end != real) {
      desk_->unit = centimetres(sensor["attributes"]["unit_of_measurement"] | "cm");
      cm = told * desk_->unit, updated = sensor["updated"] | 0u;
    }
    // Without the real height it could neither follow the desk nor stop it, so then it does nothing at all.
    blind_ = !cover() && !std::isfinite(cm);
    if (!std::isfinite(cm)) return void(gone_ = true);
    const bool up = !strcmp(state, "opening");
    desk_->heard(cm, up || !strcmp(state, "closing"), up, updated, millis());
  }
  static float centimetres(const char *unit) { return !strcmp(unit, "m") ? 100 : !strcmp(unit, "mm") ? 0.1f : !strcmp(unit, "in") ? 2.54f : 1; }

  // ---- What a finger does
  float fallen(float cm) const {
    for (const float mark : {plugin_->sitting(), plugin_->standing()})
      if (std::fabs(cm - mark) < FALLS) return mark;
    return std::round(cm);
  }
  // A click for each centimetre: the core clicks at every value of a range of twenty, so this goes up and down in one.
  static void click(const tessera::Drag &d, int cm) {
    const int at = cm % 34;
    ui::detent(d, 1 + (at < 17 ? at : 34 - at), 0, 19);
  }
  // The first tap asks, the second one for the same height goes there.
  void ask(float cm) {
    if (std::isfinite(asked_) && std::fabs(asked_ - cm) < 4 && millis() - asked_at_ < ASK) return go(asked_);
    desk_->seen();
    asked_ = std::fabs(cm - desk_->height) < LEAST ? Desk::NONE : cm;
    asked_at_ = millis();
    paint();
  }
  void go(float cm) {
    asked_ = Desk::NONE;
    cm = std::clamp(cm, low_, high_);
    bool sent;
    if (cover()) {
      JsonDocument to;
      to["position"] = std::lround((cm - low_) * 100 / (high_ - low_));
      sent = tessera::action("cover.set_cover_position", roomy::plain(entity_), to);
    } else {
      sent = tessera::wish(roomy::plain(entity_), tessera::Wish::NUMBER, value(cm));
    }
    if (sent) desk_->sent(cm, millis());
    else desk_->refused();
    paint();
  }
  void stop() {
    if (cover()) {
      tessera::action("cover.stop_cover", roomy::plain(entity_));
    } else {  // no stop for a number: send it to where it is. An action, since a wish waits until the finger rests
      JsonDocument here;
      here["value"] = strtof(value(desk_->height).c_str(), nullptr);
      tessera::action(entity_.rfind("input_", 0) == 0 ? "input_number.set_value" : "number.set_value", roomy::plain(entity_), here);
    }
    desk_->halted();
    paint();
  }
  std::string value(float cm) const {
    char text[16];
    snprintf(text, sizeof(text), "%.1f", cm / per_);
    return text;
  }

  // ---- What it says
  void say(std::string &title, std::string &line) const {
    const auto t = [&](const char *key) { return std::string(plugin_->text(key)); };
    if (!desk_) return void((title = t("choose"), line = t("choose_how")));
    if (blind_) return void((title = t("blind"), line = t("choose_how")));
    if (!there()) return void((title = t("gone"), line = t("gone_how")));
    const auto trip = [&](float to) { return trip_text(to > desk_->height, desk_->seconds_to(to)); };
    if (std::isfinite(held_) && std::fabs(held_ - desk_->height) >= LEAST) return void((title = trip(held_), line = t("let_go")));
    if (std::isfinite(asked_)) return void((title = two_ ? trip(asked_) : again(), line = t("again")));
    switch (desk_->is()) {
      case Desk::Is::SENT:
      case Desk::Is::MOVING:
        title = std::isfinite(desk_->target) ? trip(desk_->target) : t(desk_->rises() ? "going_up" : "going_down");
        return void(line = t("tap_stop"));
      case Desk::Is::SHORT: return void((title = t("short"), line = t("short_how")));
      case Desk::Is::STUCK: return void((title = t("stuck"), line = t("stuck_how")));
      case Desk::Is::STILL: break;
    }
    const bool up = plugin_->upright(desk_->height);
    title = t(up ? "standing" : "sitting");
    const uint32_t now = tessera::epoch();
    if (now >= desk_->since + 60 && desk_->since && now - desk_->since < 16 * 3600) {
      const std::string whole = tessera::fill(plugin_->text(up ? "standing_for" : "sitting_for"), "time", takes((now - desk_->since) / 60));
      if (ui::text_width(whole, Font::BODY) <= words_w_) title = whole;
    }
    if (desk_->counted) line = tessera::fill(plugin_->text("stood"), "time", takes(stood_today(now)));
  }
  // On one line it says where to, where that fits.
  std::string again() const {
    const std::string whole = plugin_->text(plugin_->upright(asked_) ? "again_stand" : "again_sit");
    return ui::text_width(whole, Font::BODY) <= words_w_ ? whole : std::string(plugin_->text("again"));
  }
  int stood_today(uint32_t now) const {
    int minutes = 0;
    for (const uint8_t m : desk_->stood) minutes += m;
    if (plugin_->upright(desk_->height) && now > desk_->counted) minutes += (now - desk_->counted) / 60;
    return minutes;
  }
  std::string takes(int minutes) const {
    if (minutes < 60) return tessera::fill(plugin_->text("minutes"), "m", std::to_string(minutes));
    return tessera::fill(tessera::fill(plugin_->text("hours"), "h", std::to_string(minutes / 60)).c_str(), "m", std::to_string(minutes % 60));
  }
  // "Up in 11 seconds", or on a small tile "Up, 11 s".
  std::string trip_text(bool up, int seconds) const {
    const std::string whole = tessera::format(plugin_->text(up ? "up_in" : "down_in"), seconds);
    return ui::text_width(whole, Font::BODY) <= words_w_ ? whole : tessera::format(plugin_->text(up ? "up_short" : "down_short"), seconds);
  }

  // ---- Where it all stands, once: after this only the number and the grip move.
  void lay(lv_obj_t *parent, bool pulls) {
    int w = w_, foot = h_;
    if (pulls) {  // the grip moves, so the part that takes the finger stands still over its whole way, and is wider
      const int x = w_ - HeightBar::wide();
      bar_.make(parent);
      bar_.lay(x, 0, h_);
      bar_.range(low_, high_);
      way_ = ui::block(parent, theme::CARD);
      lv_obj_set_style_bg_opa(way_, LV_OPA_TRANSP, 0);
      lv_obj_set_pos(way_, x - ui::mm(2), 0);
      lv_obj_set_size(way_, w_ - x + ui::mm(2), h_);
      ui::takes_drag(way_, tessera::Drags::UP_DOWN);
      w = x - ui::mm(h_ < ui::mm(25) ? 2 : 4);
    }
    const int gap = ui::mm(2);
    if (h_ >= ui::mm(25)) {  // the keys on the foot, under the number
      key_h_ = ui::mm(h_ >= ui::mm(45) ? 11 : 10), key_y_ = h_ - key_h_, key_w_ = (w - gap) / 2, key_x_ = 0;
      foot = key_y_ - ui::mm(4);
    } else if (pulls) {  // a low tile has them beside it: over each other next to the bar, each takes half the tile
      stacked_ = true;
      key_h_ = (h_ - ui::mm(1)) / 2, key_w_ = ui::mm(15), key_x_ = w - key_w_;
      w = key_x_ - ui::mm(2);
    } else if (w >= ui::mm(38)) {  // or next to each other, as high as it is
      key_h_ = h_, key_w_ = std::clamp(w * 25 / 100, ui::mm(9), ui::mm(17)), key_x_ = w - 2 * key_w_ - gap;
      w = key_x_ - ui::mm(3);
    }
    for (int i = 0; i < 2 && key_w_; ++i) {
      key_[i].make(parent);
      if (stacked_ || key_h_ > ui::mm(12)) lv_obj_set_style_radius(key_[i].part(), ui::mm(3), 0);
    }
    words_w_ = w;
    if (h_ >= ui::mm(80)) small_ = Font::BODY_LARGE;  // a page that is read from across the room
    ui::set_font(line_, small_);
    const int body = ui::cap_height(small_), space = std::min(ui::mm(3), foot / 7);
    two_ = foot >= ui::mm(14);
    for (const Font f : {Font::HEADLINE, Font::TITLE, Font::BODY}) {
      title_font_ = f;
      if (ui::cap_height(f) * 6 <= foot && ui::text_width(plugin_->text("longest"), f) <= w) break;
    }
    const int words = ui::cap_height(title_font_) + (two_ ? near() + body : 0), page = foot >= ui::mm(60) ? foot * 40 / 100 : foot;
    number_font_ = ui::fit("128", w, std::min({foot - space - words, page, ui::mm(34)}), unit());
    ui::set_value_font(number_, number_font_);
    ui::put(number_, 0, 0);
    ui::set_font(title_, title_font_);
    // Without keys under them the words stand on the foot of the tile, the number at its top.
    at_foot_ = foot == h_;
    words_y_ = at_foot_ ? h_ - words : ui::cap_height(number_font_) + space;
    // A page has room for how the day went: the minutes stood in each hour.
    const int top = words_y_ + words + ui::mm(5), rows = body + near();
    if (foot - top < rows + ui::mm(8)) return;
    bars_ = ui::bars(parent, Hue::GREY);
    lv_obj_set_pos(bars_, 0, top);
    lv_obj_set_size(bars_, w, foot - top - rows);
    for (auto &hour : hour_) hour = ui::label(parent, small_, theme::MUTED);
    hours_y_ = foot - body;
  }
  const char *unit() const { return inches_ ? "in" : "cm"; }

  // ---- What it looks like
  void paint() {
    if (std::isfinite(asked_) && millis() - asked_at_ >= ASK) asked_ = Desk::NONE;
    const bool here = there(), held = std::isfinite(held_), moves = here && desk_->on_its_way();
    const float at = here ? desk_->height : NAN;
    const float to = !here ? NAN : held ? held_ : std::isfinite(asked_) ? asked_ : std::isfinite(desk_->target) ? desk_->target : at;
    if (way_) bar_.there(here), bar_.set(at, to, plugin_->sitting(), plugin_->standing());
    // Without contact: what was heard last, resting.
    const bool heard = desk_ && desk_->known();
    // Nothing heard yet: no figure and no sign for it (the largest digits have none), only the words, at the top.
    ui::show(number_, held || heard);
    if (held || heard) ui::set_value(number_, height_text(held ? held_ : desk_->height, inches_), unit());
    ui::set_color(number_, here ? Hue::INK : Hue::GREY);
    std::string title, line;
    say(title, line);
    const Font font = ui::text_width(title, title_font_) <= words_w_ ? title_font_ : Font::BODY;
    const int broad = ui::text_width(title, font);
    ui::set_font(title_, font);
    ui::set_text(title_, title);
    // Under it, or on one line at the right edge. Half a sentence says less than none.
    const int long_ = ui::text_width(line, small_), after = broad + ui::mm(4);
    const bool more = !line.empty() && line != title && long_ <= words_w_ - (two_ ? 0 : after) && !(!two_ && std::isfinite(asked_));
    const int down = at_foot_ && two_ && !more ? near() + ui::cap_height(small_) : 0;  // alone, it stands on the foot itself
    const int under = ui::put(title_, 0, held || heard ? words_y_ + down : 0, two_ ? words_w_ : std::min(words_w_, broad + ui::px(2)));
    ui::show(line_, more);
    ui::set_text(line_, line);
    if (two_) ui::put(line_, 0, under + near(), words_w_);
    else ui::put(line_, words_w_ - long_, under - ui::cap_height(Font::BODY));
    if (key_w_) paint_keys(here, moves);
    if (bars_) paint_today(here);
  }

  // The one it stands at is filled. On its way they are one key: stop.
  void paint_keys(bool here, bool moves) {
    // Both say the same in the same size: the height as well, where both have room for it.
    std::string word[2];
    Font font = Font::BODY_LARGE;
    const int room = key_w_ - 2 * std::min(key_h_ / 3, ui::mm(3));
    const auto fits = [&](Font f) { return ui::text_width(word[0], f) <= room && ui::text_width(word[1], f) <= room; };
    for (int i = 0; i < 2; ++i) word[i] = std::string(plugin_->text(i ? "stand" : "sit")) + " " + height_text(own(i), inches_);
    if (!fits(font)) font = Font::BODY;
    if (!fits(font))
      for (int i = 0; i < 2; ++i) word[i] = plugin_->text(i ? "stand" : "sit");
    for (int i = 0; i < 2; ++i) {
      ui::show(key_[i].part(), here && !(moves && i));
      if (std::isfinite(asked_) && std::fabs(asked_ - own(i)) < 1) word[i] = plugin_->text("sure");
      key_[i].fill(moves || (here && std::fabs(desk_->height - own(i)) < LEAST) ? theme::ACCENT : theme::TRACK);
      if (moves && stacked_) key_[i].place(key_x_, key_y_, key_w_, h_, plugin_->text("stop"));
      else if (moves) key_[i].place(key_x_, key_y_, 2 * key_w_ + ui::mm(2), key_h_, plugin_->text("stop"));
      else if (stacked_) key_[i].place(key_x_, i ? key_y_ : h_ - key_h_, key_w_, key_h_, word[i], 0, font);
      else key_[i].place(key_x_ + i * (key_w_ + ui::mm(2)), key_y_, key_w_, key_h_, word[i], 0, font);
    }
  }

  void paint_today(bool here) {
    const uint32_t now = tessera::epoch();
    const bool there = here && now && desk_->counted;
    for (auto *part : {bars_, hour_[0], hour_[1], hour_[2]}) ui::show(part, there);
    if (!there) return;
    const int hour = tessera::local_time(now).hour;
    int first = std::min(7, hour), last = std::max(19, hour);
    for (int i = 0; i < first; ++i) if (desk_->stood[i]) first = i;
    float minutes[24];
    for (int i = first; i <= last; ++i) minutes[i - first] = i > hour ? NAN : desk_->stood[i];
    tessera::BarsLook look;
    look.low = 0, look.high = 60;
    ui::set_bars(bars_, {minutes, size_t(last - first + 1)}, look);
    const int which[] = {first, hour, last};
    int free = 0;
    for (int i : {0, 2, 1}) {
      const auto at = ui::bar_span(bars_, which[i] - first);
      const std::string text = i == 1 ? std::string(plugin_->text("now")) : std::to_string(which[i]) + ":00";
      const int wide = ui::text_width(text, small_), x = i == 0 ? 0 : i == 2 ? words_w_ - wide : at.x + (at.width - wide) / 2;
      ui::set_text(hour_[i], text);
      ui::put(hour_[i], x, hours_y_);
      if (i == 0) free = wide + ui::mm(2);
      if (i == 1) ui::show(hour_[1], x >= free && x + wide + ui::mm(2) <= words_w_ - ui::text_width(std::to_string(last) + ":00", small_));
    }
  }

  DeskHeight *plugin_;
  Desk *desk_ = nullptr;
  tessera::Text entity_, sensor_;
  int w_ = 0, h_ = 0, index_ = -1, words_y_ = 0, words_w_ = 0, hours_y_ = 0;
  int key_x_ = 0, key_y_ = 0, key_w_ = 0, key_h_ = 0;
  float low_ = 62, high_ = 127, per_ = 1;         // the desk's way in centimetres; how many go in one of the number's own
  float held_ = Desk::NONE, asked_ = Desk::NONE;  // what a finger holds; what a first tap asked for
  uint32_t grabbed_ = 0, asked_at_ = 0;
  bool inches_ = false, gone_ = true, blind_ = false, stopping_ = false, two_ = true, stacked_ = false, at_foot_ = false;
  Font title_font_ = Font::TITLE, number_font_ = Font::VALUE, small_ = Font::BODY;
  HeightBar bar_;
  Key key_[2];
  lv_obj_t *number_{}, *title_{}, *line_{}, *way_{}, *bars_{}, *hour_[3]{};
};

}  // namespace

std::string height_text(float cm, bool inches) { return std::to_string(int(std::lround(inches ? cm / 2.54f : cm))); }

Desk &DeskHeight::desk(const std::string &entity) {
  Desk *free = &desks_[0];
  for (Desk &d : desks_) {
    if (roomy::same(d.entity, entity)) return d;
    if (d.entity.empty() && !free->entity.empty()) free = &d;
  }
  *free = Desk();
  free->entity = roomy::text(entity);
  return *free;
}
void DeskHeight::keep(bool standing, float cm) const {
  if (number::Number *n = standing ? standing_ : sitting_) n->make_call().set_value(cm).perform();
}

void DeskHeight::ask_today(Desk &desk, const std::string &sensor) {
  const uint32_t now = tessera::epoch();
  if (!now || sensor.empty() || (desk.asked_at && now - desk.asked_at < 600)) return;
  desk.asked_at = now;
  const tessera::LocalTime t = tessera::local_time(now);
  const time_t midnight = time_t(now) - t.hour * 3600 - t.minute * 60 - t.second;
  struct tm utc;
  gmtime_r(&midnight, &utc);
  char start[24];
  strftime(start, sizeof(start), "%Y-%m-%dT%H:%M:00Z", &utc);
  JsonDocument request;
  request["ask"] = "recorder/statistics_during_period";
  JsonObject data = request["data"].to<JsonObject>();
  data["start_time"] = start;
  data["statistic_ids"].to<JsonArray>().add(sensor);
  data["period"] = "5minute";
  data["types"].to<JsonArray>().add("mean");
  desk.id = tessera::send(this, request.as<JsonObjectConst>());
}
// A value for every five minutes; the last one ends now.
void DeskHeight::on_message(JsonObjectConst message) {
  const uint32_t id = message["re"] | 0u, now = tessera::epoch();
  for (Desk &d : desks_) {
    if (!id || d.id != id || !now || !(message["ok"] | false)) continue;
    const JsonArrayConst means = message["result"]["mean"];
    if (!means.size()) return;
    const tessera::LocalTime t = tessera::local_time(now);
    int slot = (t.hour * 60 + t.minute) / 5 - int(means.size());
    std::fill(std::begin(d.stood), std::end(d.stood), 0);
    for (JsonVariantConst v : means) {
      if (slot >= 0 && v.is<float>() && upright(v.as<float>() * d.unit)) d.stood[slot / 12] += 5;
      ++slot;
    }
    d.counted = now / 300 * 300;
    // Home Assistant's own moment of the height starts again when it does; these do not.
    const bool up = upright(d.height);
    int run = 0;
    for (int i = int(means.size()) - 1; i >= 0 && upright((means[i] | 0.0f) * d.unit) == up; --i) ++run;
    if (d.known() && run) d.since = d.since ? std::min(d.since, d.counted - run * 300) : d.counted - run * 300;
  }
}

void DeskHeight::setup() {
  add_tile("desk", [this]() { return desk_tile(this); });
  add_card("heights", [this]() { return heights_window(this); }, true);
}
tessera::Tile *desk_tile(DeskHeight *plugin) { return new DeskTile(plugin); }

}  // namespace esphome::desk_height
