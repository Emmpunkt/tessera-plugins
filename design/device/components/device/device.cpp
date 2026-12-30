// A device Tessera has no tile for, in the look of Tessera's own tiles (design/native.md): a robot mower that starts,
// pauses and goes home. native.h draws all of it and knows every size, so this file says only what is the mower's. For
// another device change four things: the icon and the hue in create(), the words and colours of its states, its keys, and
// what they send. The manifest names the domain and the actions.
//
//   1x1       the icon, the name, the state: a tap starts it, or pauses it
//   2x1       the same with its two keys at the right
//   taller    its state large, the keys under it; a whole page is that with larger keys
#include "device.h"
#include "native.h"

namespace esphome::device {

class Mower : public tessera::Tile {
 public:
  explicit Mower(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    name_ = roomy::text(std::string(c.name));
    entity_ = roomy::text(std::string(c.entity));
    native_.make(c, 0xF11F7, theme::ha::TEAL);  // robot-mower, in the colour of Tessera's robots
    native_.keys(2);
  }

  void on_state(JsonObjectConst data) override {
    const std::string state = data["state"] | "unavailable";
    // At work it is in its hue, at rest it is grey, and red only when somebody has to go and look.
    static constexpr struct {
      const char *state, *word;
      Native::State shown;
    } KNOWN[] = {{"mowing", "mowing", Native::ON},   {"returning", "returning", Native::ON},
                 {"paused", "paused", Native::OFF},  {"docked", "docked", Native::OFF},
                 {"error", "stuck", Native::ATTENTION}};
    const char *word = "offline";
    Native::State shown = Native::UNAVAILABLE;
    for (const auto &k : KNOWN)
      if (state == k.state) word = k.word, shown = k.shown;
    mowing_ = state == "mowing";
    native_.key(0, mowing_ ? 0xF03E4 : 0xF040A);  // pause, play
    native_.key(1, 0xF05F8, state != "docked");   // home
    native_.set(name_.empty() ? data["name"] | "" : roomy::plain(name_), plugin_->text(word), shown);
    there_ = shown != Native::UNAVAILABLE;
  }

  void on_tap() override {
    if (!there_) return;
    const char *what = native_.hit() == 1 ? "lawn_mower.dock" : mowing_ ? "lawn_mower.pause" : "lawn_mower.start_mowing";
    tessera::action(what, roomy::plain(entity_));  // the new state comes back in on_state
  }

  void on_theme() override { native_.theme(); }

 private:
  const tessera::Plugin *plugin_;
  Native native_;
  tessera::Text name_, entity_;
  bool mowing_ = false, there_ = false;
};

void DevicePlugin::setup() {
  add_tile("mower", [this]() { return new Mower(this); });
}

}  // namespace esphome::device
