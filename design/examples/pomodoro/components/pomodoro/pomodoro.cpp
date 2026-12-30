// How long still? The answer is "18 min", and a tomato: green when you start, ripening from its foot while you work and red
// when the time is up. In the break it is a slice, and each fifth of the break one of its five chambers is eaten.
//
//   timer.h       the clock alone: what runs, what is left of it, which session of the round it is
//   fruit.h       what a tomato looks like at a point: light, folds, leaves, and the slice; numbers only
//   fruit_view.h  those as masks, once for every size, in colours that say how ripe it is
//   face          the layout for each shape of tile, and the keys. The window is the same face as a page
//
// Here is what ties them together: one timer for the whole screen, its tile, its window, its popup and its place in the top
// bar. Worth taking over: the face that serves both a tile and a window, and a tile that runs on the screen alone.
#include "pomodoro.h"
#include "esphome/core/hal.h"
#include "face.h"

namespace esphome::pomodoro {
namespace {

int minutes(const tessera::TileContext &c, const char *option, int usual) { return std::clamp(c.options[option] | usual, 1, 90); }

class TimerTile : public tessera::Tile {
 public:
  explicit TimerTile(Pomodoro *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    tile_ = c.tile;
    page_ = c.full;
    rhythm_ = {minutes(c, "focus", 25), minutes(c, "rest", 5), minutes(c, "long_rest", 15)};
    face_.make(plugin_, c.parent, c.width, c.height, c.full, *c.name ? c.name : plugin_->text("name"));
  }

  // The timer is the screen's own; data comes only from an example (preview.yaml), which shows it at one moment.
  void on_state(JsonObjectConst data) override {
    const std::string phase = data["phase"] | "";
    if ((example_ = !phase.empty())) {
      shown_ = {};
      shown_.phase = phase == "focus" ? Phase::FOCUS : phase == "break" ? Phase::REST : phase == "long_break" ? Phase::LONG_REST : Phase::READY;
      shown_.paused = data["paused"] | false;
      shown_.done = std::clamp(data["done"] | 0, 0, ROUND);
      if (shown_.phase != Phase::READY) shown_.total = rhythm_.minutes(shown_.phase) * 60, shown_.left = std::clamp(data["left"] | 0, 0, shown_.total);
    }
  }

  void on_tick(uint32_t epoch) override {
    const Moment m = example_ ? shown_ : plugin_->timer.at(millis());
    face_.show(m, m.phase == Phase::READY ? rhythm_ : plugin_->timer.rhythm, epoch, ui::card_color());
  }

  void on_theme() override {
    face_.look_changed();
    on_tick(tessera::epoch());
  }

  // A key does what it says. Without one a tap sets a timer going that stands still, and opens one that runs, so that a
  // hand that brushes past never stops it.
  void on_tap() override {
    if (example_) plugin_->timer.take(shown_, millis()), example_ = false;
    if (plugin_->timer.ready()) plugin_->timer.rhythm = rhythm_;
    const bool stands = !plugin_->timer.at(millis()).runs();
    if (!plugin_->press(face_.touched(tessera::tap_point()))) {
      if (stands && !face_.has_keys()) plugin_->press(Key::MAIN);
      else if (!page_) tessera::open_card(plugin_->plugin_id(), "session", "", tile_);
    }
    on_tick(tessera::epoch());
  }

 private:
  Pomodoro *plugin_;
  Face face_;
  Rhythm rhythm_;
  Moment shown_;
  int tile_ = -1;
  bool page_ = false, example_ = false;
};

// The window a tap opens: the tile as a page, with every key.
class Session : public tessera::Card {
 public:
  explicit Session(Pomodoro *plugin) : plugin_(plugin) {}
  void open(const tessera::CardContext &c) override {
    face_.is_window();
    face_.make(plugin_, c.parent, c.width, c.height, true, "");
    on_tick(tessera::epoch());
  }
  void on_tick(uint32_t epoch) override { face_.show(plugin_->timer.at(millis()), plugin_->timer.rhythm, epoch, ui::color(theme::PAGE)); }
  void on_theme() override {
    face_.look_changed();
    on_tick(tessera::epoch());
  }
  void on_tap() override {
    if (plugin_->press(face_.touched(tessera::tap_point()))) on_tick(tessera::epoch());
  }

 private:
  Pomodoro *plugin_;
  Fruits::InFront front_{1};
  Face face_;
};

// The time is up: the ripe tomato after a session, the next green one after a break.
class TimeUp : public tessera::Popup, public Drawing {
 public:
  TimeUp(Pomodoro *plugin, bool rest) : plugin_(plugin), rest_(rest) {}

  void open(const tessera::PopupContext &c) override {
    const Timer &timer = plugin_->timer;
    const Moment m = timer.at(millis());
    make(c.parent);
    place(0, 0, c.key, c.key);
    fruit_.make(WholeFruit::across(c.key));
    std::string what = plugin_->text(rest_ ? "time_for_break" : "ready_again"), more;
    if (rest_) {
      more = tessera::format(plugin_->text("back_in"), timer.rhythm.minutes(m.phase));
      if (const uint32_t now = tessera::epoch()) more = tessera::fill(plugin_->text("back_at"), "time", tessera::clock_text(now + m.left));
    } else {
      more = counted(plugin_->text("next"), m.done + 1);
    }
    const Font large = ui::text_width(what, Font::HEADLINE) <= c.width ? Font::HEADLINE : Font::TITLE;
    const Font quiet = ui::text_width(more, Font::BODY_LARGE) <= c.width ? Font::BODY_LARGE : Font::BODY;
    auto *said = ui::label(c.parent, large);
    auto *under = ui::label(c.parent, quiet, theme::MUTED);
    ui::set_text(said, what);
    ui::set_text(under, more);
    int y = ui::put(said, 0, c.key + ui::mm(4), c.width);
    y = ui::put(under, 0, y + ui::mm(2) + ui::px(2), c.width) + ui::mm(5);
    const int high = std::max(ui::mm(9), ui::line_height(Font::BODY_LARGE) + ui::mm(2)), gap = ui::mm(2), wide = (c.width - gap) / 2;
    key(c.parent, plugin_->text(rest_ ? "skip" : "later"), 0, y, wide, high, theme::TRACK, theme::INK);
    main_ = key(c.parent, plugin_->text(rest_ ? "take_it" : "start"), wide + gap, y, c.width - wide - gap, high, theme::TRACK, theme::ON_ACCENT);
    keys_ = y, half_ = wide + gap / 2;
    on_theme();
  }
  void on_theme() override {
    again();
    lv_obj_set_style_bg_color(main_, lv_color_darken(WholeFruit::skin(1), 20), 0);
  }
  void on_tick(uint32_t) override {
    if (++shown_ > SECONDS) tessera::close_popup(plugin_);
  }
  void on_tap() override {
    const tessera::Point at = tessera::tap_point();
    if (at.y < keys_) return;
    if (rest_ && at.x < half_) plugin_->press(Key::SKIP);
    if (!rest_ && at.x >= half_) plugin_->press(Key::MAIN);
    tessera::close_popup(plugin_);
  }

 protected:
  void paint(const Pen &pen) override { fruit_.draw(pen, 0, 0, rest_ ? 1 : 0); }

 private:
  static constexpr int SECONDS = 90;
  static lv_obj_t *key(lv_obj_t *parent, const char *text, int x, int y, int w, int h, theme::Role fill, theme::Role ink) {
    auto *block = ui::block(parent, fill);
    lv_obj_set_style_radius(block, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_pos(block, x, y);
    lv_obj_set_size(block, w, h);
    ui::takes_taps(block);
    const Font font = ui::text_width(text, Font::BODY_LARGE) + ui::mm(3) <= w ? Font::BODY_LARGE : Font::BODY;
    auto *word = ui::label(block, font, ink);
    ui::set_text(word, text);
    ui::put(word, (w - ui::text_width(text, font)) / 2, (h - ui::cap_height(font)) / 2);
    return block;
  }
  Pomodoro *plugin_;
  bool rest_;
  int keys_ = 0, half_ = 0, shown_ = 0;
  lv_obj_t *main_{};
  Fruits::InFront front_{2};
  WholeFruit fruit_;
};

}  // namespace

void Pomodoro::setup() {
  add_tile("timer", [this]() { return new TimerTile(this); });
  add_card("session", [this]() { return new Session(this); });
  add_bar_item("left", [this]() {
    tessera::BarItem item;
    const Moment m = timer.at(millis());
    item.shown = m.phase != Phase::READY;
    item.icon = 0xF051B;
    item.text = m.paused ? std::string(text("paused")) : std::to_string((m.left + 59) / 60) + " " + text("min");
    return item;
  });
}

void Pomodoro::on_interval(uint32_t now) {
  if (const Phase what = timer.move(now); what != Phase::READY) over(what);
}

void Pomodoro::over(Phase what) {
  const bool rest = what == Phase::FOCUS;  // a session ended, so now there is a break
  tessera::refresh();
  JsonDocument fields;
  fields["what"] = rest ? "focus" : "break";
  tessera::emit(this, "over", fields.as<JsonObjectConst>());
  if (popup_ == nullptr || popup_->state) tessera::show_popup(this, [this, rest]() { return new TimeUp(this, rest); });
}

bool Pomodoro::press(Key key) {
  const uint32_t now = millis();
  switch (key) {
    case Key::NONE: return false;
    case Key::MAIN:
      if (timer.at(now).runs()) timer.pause(now);
      else timer.start(now);
      break;
    case Key::STOP:
    case Key::SKIP: timer.wait(now); break;
    case Key::REST: timer.rest(now); break;
    case Key::OVER: timer.start_over(now); break;
  }
  tessera::refresh();
  return true;
}

bool Pomodoro::settings(tessera::SettingsPage &page) {
  page.icon = "\U000F051B";
  page.toggle(text("popup"), [this] { return popup_ == nullptr || popup_->state; },
              [this](bool on) { if (popup_ != nullptr) on ? popup_->turn_on() : popup_->turn_off(); });
  return true;
}

}  // namespace esphome::pomodoro
