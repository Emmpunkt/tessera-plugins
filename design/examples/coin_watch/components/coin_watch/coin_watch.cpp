// What does the coin cost now, and was it a good day? The price is the tile, and the line beside or under it is how the last
// 24 hours went: green when it costs more than yesterday, red when it costs less, with a dotted line at yesterday's price and
// a dot at now. Nothing else has a colour.
//
//   low        one coin or a few beside each other, each its name, its price and its line
//   high       the first coin large, the others as rows under it
//   wide       the first coin large at the left, the others in a column beside it
//
// CoinTile hands the data to a Face; the Face shares the room out over CoinViews (coin_view.h), which know how one coin is
// drawn in each form; coin.h writes the numbers. At the end CoinWatch asks for each coin's day, once for all tiles.
#include "coin_watch.h"
#include "coin_view.h"
#include "esphome/core/hal.h"

namespace esphome::coin_watch {
namespace {

constexpr int COINS = 8;  // the most a person can choose (tessera-plugin.yaml)

// The coins of a tile, or the one of the card, and how they share the room.
class Face {
 public:
  explicit Face(CoinWatch *plugin) : scene_{plugin} {}

  void choose(JsonObjectConst options) {
    snprintf(scene_.currency, sizeof(scene_.currency), "%s", options["currency"] | "eur");
    for (JsonObjectConst pick : options["coins"].as<JsonArrayConst>()) {
      const char *id = pick["value"] | "";
      if (count_ == COINS || !*id) continue;
      // The words the person picked say its name before its price is here: "Bitcoin · BTC".
      const std::string label = pick["label"] | "";
      const size_t dot = label.rfind(" · ");
      add(id, label.substr(0, dot).c_str());
      if (dot != std::string::npos) coins_[count_ - 1].set_symbol(label.c_str() + dot + strlen(" · "));
    }
  }
  // The card: one coin, whose name its title says.
  void choose_one(const char *coin, const char *currency) {
    snprintf(scene_.currency, sizeof(scene_.currency), "%s", currency);
    scene_.named = true;
    add(coin, "");
  }

  void build(lv_obj_t *parent, int w, int h, int columns) {
    parent_ = parent, w_ = w, h_ = h;
    title_ = ui::label(parent, Font::TITLE);
    hint_ = ui::text(parent, Font::BODY, theme::MUTED);
    const int others = count_ - 1, row = CoinView::row_height(false) + ui::mm(2) + ui::px(3);
    if (!count_) return;
    if (scene_.named) return add_view(0, Form::LARGE, {0, 0, w, h});
    if (!others) return add_view(0, alone(w, h), {0, 0, w, h});
    if (h < ui::mm(20)) return band(std::clamp(w / ui::mm(24), 1, std::min(count_, columns)), {0, 0, w, h});
    const int gutter = ui::mm(5);
    if (w >= ui::mm(65) && w * 100 >= h * 125) {
      if (others == 1) return band(2, {0, 0, w, h});
      const int left = (w - gutter) * 58 / 100;
      add_view(0, alone(left, h), {0, 0, left, h});
      hairline(left + gutter / 2, 0, 1, h);
      return list(std::min(others, h / row), {left + gutter, 0, w - left - gutter, h}, 0);
    }
    // The first coin keeps nearly half of it, and at least what its line needs.
    const int first = std::max(h * 46 / 100, ui::mm(w >= ui::mm(34) ? 12 : 16)), shown = std::min(others, (h - first) / row);
    const int air = ui::mm(1) + ui::px(5);
    const int high = shown == 1 ? air + CoinView::row_height(false) : std::min((h - first) / std::max(1, shown), row * 5 / 4) * shown;
    add_view(0, alone(w, h - high - air), {0, 0, w, h - high - (shown ? air : 0)});
    if (shown) list(shown, {0, h - high, w, high}, air);
  }

  void read(JsonObjectConst data) {
    const std::string wait = data["wait"] | "";
    failed_ = wait == "failed" || wait == "refused" || wait == "too_large";
    scene_.stale = data["stale"] | false;
    for (JsonObjectConst item : data["items"].as<JsonArrayConst>())
      for (int i = 0; i < count_; ++i)
        if (!strcmp(coins_[i].id, item["id"] | "")) coins_[i].read(item);
  }

  void paint() {
    const bool speaks = !count_ || failed_;
    ui::show(title_, speaks), ui::show(hint_, speaks);
    for (int i = 0; i < hairlines_; ++i) ui::show(hairline_[i], !speaks);
    for (int i = 0; speaks && i < views_; ++i) view_[i].hide();
    if (speaks) return speak(scene_.text(failed_ ? "failed" : "choose"), scene_.text(failed_ ? "failed_hint" : "choose_hint"));
    // Coins of one form agree on their sizes before they are drawn: once for the price, and again for how wide it is then.
    Common common[4];
    for (int round = 0; round < 2; ++round)
      for (int i = 0; i < views_; ++i) view_[i].agree(coin_of(i), scene_, common[int(view_[i].form)]);
    for (int i = 0; i < views_; ++i) view_[i].lay(coin_of(i), scene_, common[int(view_[i].form)]);
  }
  // Whether the day of a coin came in since it was painted.
  bool old() const {
    for (int i = 0; i < views_; ++i)
      if (view_[i].old(coin_of(i), scene_)) return true;
    return false;
  }
  // The coin under a finger, or the nearest one.
  const Coin *at(int x, int y) const {
    const Coin *near = nullptr;
    int least = INT32_MAX;
    for (int i = 0; i < views_; ++i) {
      const Box &b = view_[i].box;
      const int away = std::max({b.x - x, x - b.x - b.w, 0}) + std::max({b.y - y, y - b.y - b.h, 0});
      if (away < least) least = away, near = &coin_of(i);
    }
    return failed_ ? nullptr : near;
  }
  const char *currency() const { return scene_.currency; }

 private:
  void add(const char *id, const char *name) {
    Coin &c = coins_[count_++];
    snprintf(c.id, sizeof(c.id), "%s", id);
    snprintf(c.name, sizeof(c.name), "%s", *name ? name : id);
  }
  const Coin &coin_of(int view) const { return coins_[view_[view].coin]; }

  // The form of a coin that has this room to itself.
  static Form alone(int w, int h) {
    if (h >= ui::mm(27) && w >= ui::mm(40)) return Form::LARGE;
    return w * 10 >= h * 18 && w >= ui::mm(32) ? Form::BESIDE : Form::STACK;
  }
  void add_view(int coin, Form form, Box box) { view_[views_++].make(parent_, coin, form, box); }
  void hairline(int x, int y, int w, int h) {
    lv_obj_t *line = hairline_[hairlines_++] = ui::block(parent_, theme::LINE);
    lv_obj_set_style_radius(line, 0, 0);
    lv_obj_set_pos(line, x, y);
    lv_obj_set_size(line, w, h);
  }
  // The first coins beside each other, all alike.
  void band(int n, Box at) {
    const int gap = ui::mm(3), w = (at.w - (n - 1) * gap) / n;
    for (int i = 0; i < n; ++i) {
      if (i) hairline(i * (w + gap) - gap / 2, 0, 1, at.h);
      add_view(i, alone(w, at.h), {i * (w + gap), 0, w, at.h});
    }
  }
  // The coins after the first, under each other: they share the height, the first at its top and the last on its foot. `air`:
  // the room under a hairline over the list. In a high column each gets the form of a tile of its own.
  void list(int n, Box at, int air) {
    if (air) hairline(at.x, at.y, at.w, 1);
    const bool tiles = at.h / n >= ui::mm(20), grand = w_ >= ui::mm(110) && at.h / n >= CoinView::row_height(true) + ui::mm(4);
    const int own = tiles ? at.h / n - ui::mm(5) : CoinView::row_height(grand), top = at.y + air;
    for (int i = 0; i < n; ++i) {
      const int gap = n > 1 ? (at.h - air - n * own) / (n - 1) : 0, y = top + i * (own + gap);
      if (i) hairline(at.x, y - gap / 2, at.w, 1);
      add_view(1 + i, tiles ? alone(at.w, own) : Form::ROW, {at.x, y, at.w, own});
      view_[views_ - 1].grand(grand && !tiles);
    }
  }
  // No coin chosen, or no answer: one sentence where the price would be, and under it what to do, where that fits.
  void speak(const std::string &title, const std::string &hint) {
    const Font face = ui::fit(title, w_, ui::mm(5));
    const int lines = ui::text_width(hint, Font::BODY) * 11 / 10 / w_ + 1, high = lines * ui::line_height(Font::BODY);
    const bool both = high + ui::mm(2) + ui::cap_height(face) <= h_;
    ui::show(hint_, both);
    ui::set_text(hint_, hint);
    lv_obj_set_size(hint_, w_, high);
    const int foot = both ? ui::put(hint_, 0, ui::FOOT) - (lines - 1) * ui::line_height(Font::BODY) - ui::cap_height(Font::BODY) - ui::mm(2) : h_;
    ui::set_font(title_, face);
    ui::set_text(title_, title);
    ui::put(title_, 0, foot - ui::cap_height(face), w_);
  }

  Scene scene_;
  Coin coins_[COINS];
  CoinView view_[COINS];
  lv_obj_t *parent_{}, *hairline_[COINS]{}, *title_{}, *hint_{};
  int count_ = 0, views_ = 0, hairlines_ = 0, w_ = 0, h_ = 0;
  bool failed_ = false;
};

class CoinTile : public tessera::Tile {
 public:
  explicit CoinTile(CoinWatch *plugin) : plugin_(plugin), face_(plugin) {}
  void create(const tessera::TileContext &c) override {
    tile_ = c.tile;
    face_.choose(c.options);
    face_.build(c.parent, c.width, c.height, c.columns);
    face_.paint();
  }
  void on_state(JsonObjectConst data) override {
    face_.read(data);
    face_.paint();
  }
  void on_tick(uint32_t) override { if (face_.old()) face_.paint(); }
  void on_theme() override { face_.paint(); }
  void on_tap() override {
    const tessera::Point at = tessera::tap_point();
    const Coin *coin = face_.at(at.x, at.y);
    if (!coin) return;
    snprintf(plugin_->card_coin, sizeof(plugin_->card_coin), "%s", coin->id);
    snprintf(plugin_->card_currency, sizeof(plugin_->card_currency), "%s", face_.currency());
    tessera::open_card(plugin_->plugin_id(), "coin", "", tile_, coin->name);
  }

 private:
  CoinWatch *plugin_;
  Face face_;
  int tile_ = -1;
};

// A coin's card: the same drawing with the whole glass to itself.
class CoinCard : public tessera::Card {
 public:
  explicit CoinCard(CoinWatch *plugin) : plugin_(plugin), face_(plugin) {}
  void open(const tessera::CardContext &c) override {
    face_.choose_one(plugin_->card_coin, plugin_->card_currency);
    face_.build(c.parent, c.width, c.height, 1);
    face_.paint();
  }
  void on_state(JsonObjectConst data) override {
    face_.read(data);
    face_.paint();
  }
  void on_tick(uint32_t) override { if (face_.old()) face_.paint(); }
  void on_theme() override { face_.paint(); }

 private:
  CoinWatch *plugin_;
  Face face_;
};

}  // namespace

// ---- The plugin, and the day of each coin

void CoinWatch::setup() {
  add_tile("coins", [this]() { return new CoinTile(this); });
  add_card("coin", [this]() { return new CoinCard(this); }, true);
}

const Day &CoinWatch::day(const char *coin, const char *currency) {
  static constexpr uint32_t PATIENCE = 25;  // seconds to wait for an answer
  static const Day NONE;
  if (!*coin || !*currency) return NONE;  // a window opened without a coin asks nothing
  const uint32_t now = millis() / 1000 + 1;
  const int at = find(coin, currency);
  if (asking_ >= 0 && now - asked_at_ > PATIENCE) days_[asking_].next = now + 60, asking_ = -1;
  if (asking_ < 0 && int32_t(now - days_[at].next) >= 0) ask(at, now);
  return days_[at];
}

// Where the day of a coin is kept. A new one takes the place of the oldest when there are many.
int CoinWatch::find(const char *coin, const char *currency) {
  static constexpr int KEPT = 24;
  int at = asking_ == 0 ? 1 : 0;  // never the one whose answer is on its way
  for (int i = 0; i < int(days_.size()); ++i) {
    if (!strcmp(days_[i].coin, coin) && !strcmp(days_[i].currency, currency)) return i;
    if (i != asking_ && int32_t(days_[i].next - days_[at].next) < 0) at = i;
  }
  if (days_.size() < KEPT) days_.emplace_back(), at = days_.size() - 1;
  Day fresh;
  fresh.version = days_[at].version + 1;
  fresh.next = millis() / 1000 + 1;
  snprintf(fresh.coin, sizeof(fresh.coin), "%s", coin);
  snprintf(fresh.currency, sizeof(fresh.currency), "%s", currency);
  days_[at] = fresh;
  return at;
}

void CoinWatch::ask(int day, uint32_t now) {
  static constexpr uint32_t AGAIN = 15 * 60;
  JsonDocument request;
  request["ask"] = "fetch:day";
  request["data"]["coin"] = days_[day].coin;
  request["data"]["currency"] = days_[day].currency;
  asked_ = tessera::send(this, request.as<JsonObjectConst>());
  if (asked_) asking_ = day, asked_at_ = now;
  days_[day].next = now + (asked_ ? AGAIN : 10);
}

void CoinWatch::on_message(JsonObjectConst message) {
  if (asking_ < 0 || (message["re"] | 0u) != asked_) return;
  Day &d = days_[asking_];
  asking_ = -1;
  if (!(message["ok"] | false)) {
    d.next = millis() / 1000 + 90;  // the free service says no now and then: the line stays, and it is asked again
    return;
  }
  JsonObjectConst answer = message["result"];
  d.first = answer["first"] | 0u;
  d.count = 0;
  for (JsonVariantConst v : answer["close"].as<JsonArrayConst>())
    if (d.count < Day::MOST) d.close[d.count++] = v | NAN;
  ++d.version;
  tessera::refresh();
}

}  // namespace esphome::coin_watch
