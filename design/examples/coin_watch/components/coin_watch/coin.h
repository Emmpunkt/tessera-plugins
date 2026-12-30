#pragma once
// What is known of a coin, and how its numbers are written. Nothing here draws.
#include <cctype>
#include <cmath>
#include <cstdio>
#include <string>
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::coin_watch {

// The last 24 hours of one coin in one currency: a price every half hour, as CoinGecko keeps it.
struct Day {
  static constexpr int MOST = 50;
  static constexpr uint32_t STEP = 30 * 60;  // seconds between two prices
  char coin[64] = "", currency[8] = "";
  float close[MOST] = {};
  int count = 0;
  uint32_t first = 0;    // the moment of the first price
  uint32_t version = 0;  // counts its answers: a tile draws again when it changed
  uint32_t next = 0;     // when to ask again, on the screen's own running clock
};

struct Coin {
  char id[64] = "", name[48] = "", symbol[12] = "";
  float price = NAN, change = NAN, high = NAN, low = NAN, cap = NAN, volume = NAN, peak = NAN;

  // The price of 24 hours ago, which the change is counted from.
  float open() const { return std::isfinite(change) && change > -100 ? price / (1 + change / 100) : NAN; }
  void read(JsonObjectConst d) {
    price = d["price"] | NAN, change = d["change"] | NAN, high = d["high"] | NAN, low = d["low"] | NAN;
    cap = d["cap"] | NAN, volume = d["volume"] | NAN, peak = d["ath"] | NAN;
    if (const char *is = d["name"] | ""; *is) snprintf(name, sizeof(name), "%s", is);
    if (const char *is = d["symbol"] | ""; *is) set_symbol(is);
  }
  void set_symbol(const char *is) {
    snprintf(symbol, sizeof(symbol), "%s", is);
    for (char *c = symbol; *c; ++c) *c = char(toupper(uint8_t(*c)));
  }
};

// 44993.4 as the screen's language writes it: 44,993.4 or 44.993,4. Without its sign.
inline std::string number_text(const tessera::Plugin &plugin, float value, int decimals) {
  char raw[40];
  snprintf(raw, sizeof(raw), "%.*f", decimals, double(std::fabs(value)));
  std::string whole = raw, part;
  if (const size_t dot = whole.find('.'); dot != std::string::npos) part = plugin.text("decimal") + whole.substr(dot + 1), whole.resize(dot);
  for (int at = int(whole.size()) - 3; at > 0; at -= 3) whole.insert(at, plugin.text("thousands"));
  return whole + part;
}

// A price with the digits that matter: 44,993 and 1,437.85 and 0.7013 and 0.04310.
// `like`: with as many digits as this other price has, for a difference that stands beside it.
inline std::string price_text(const tessera::Plugin &plugin, float price, float like = NAN) {
  if (!std::isfinite(price)) return "";
  const float size = std::fabs(std::isfinite(like) ? like : price);
  int decimals = size >= 10000 ? 0 : size >= 1 ? 2 : 4;
  if (size > 0 && size < 0.1f) decimals = std::min(9, 3 - int(std::floor(std::log10(size))));
  return number_text(plugin, price, decimals);
}

// 905464276823 as "905 B".
inline std::string sum_text(const tessera::Plugin &plugin, float sum) {
  const float unit = sum >= 1e12f ? 1e12f : sum >= 1e9f ? 1e9f : 1e6f, n = sum / unit;
  const char *key = unit == 1e12f ? "trillion" : unit == 1e9f ? "billion" : "million";
  return tessera::fill(plugin.text(key), "n", number_text(plugin, n, n >= 100 ? 0 : n >= 10 ? 1 : 2));
}

// With its sign in front. A hyphen is short beside a plus: a true minus, where the font has one.
inline std::string signed_text(float value, const std::string &text, tessera::Font font) {
  return (value >= 0 ? "+" : tessera::ui::covers("\u2212", font) ? "\u2212" : "-") + text;
}

}  // namespace esphome::coin_watch
