#pragma once
#include "esphome/core/component.h"
#include "coin.h"

namespace esphome::coin_watch {

// The plugin: an ESPHome component and a tessera::Plugin. It registers the tile and its card, and asks for the line of each
// coin on the glass once, whichever tiles show it.
class CoinWatch : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void on_message(JsonObjectConst message) override;
  // The day of a coin, asked for when it is not known or old; its `count` is 0 until the answer is here.
  const Day &day(const char *coin, const char *currency);
  // What the tile that opens the card hands it: a card gets the tile's data, not its options.
  char card_coin[64] = "", card_currency[8] = "";

 private:
  int find(const char *coin, const char *currency);
  void ask(int day, uint32_t now);
  tessera::List<Day> days_;  // in PSRAM: about 300 bytes each
  uint32_t asked_ = 0, asked_at_ = 0;
  int asking_ = -1;          // the day the question on its way is for: one at a time, the service allows few
};

}  // namespace esphome::coin_watch
