#pragma once
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::recipes {

class Recipes : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
};

// One recipe each (design/SKILL.md, "The recipes"): the file that makes it is the one to copy.
tessera::Tile *course(const tessera::Plugin *plugin);  // course.cpp: a value over time
tessera::Card *window(const tessera::Plugin *plugin);  // window.cpp: the window a tap on it opens
tessera::Tile *hours(const tessera::Plugin *plugin);   // hours.cpp: amounts per hour, one of them now
tessera::Tile *gauge(const tessera::Plugin *plugin);   // gauge.cpp: a reading on a scale everybody knows
tessera::Tile *next(const tessera::Plugin *plugin);    // next.cpp: what comes first, and what comes after it
tessera::Tile *week(const tessera::Plugin *plugin);    // week.cpp: a row for each day, a range on one scale
tessera::Tile *sky(const tessera::Plugin *plugin);     // sky.cpp: the thing itself, drawn with pen.h
tessera::Tile *words(const tessera::Plugin *plugin);   // words.cpp: the letters are the picture, one word of them large
tessera::Tile *route(const tessera::Plugin *plugin);   // route.cpp: a way with something on it, a stretch of it standing out
tessera::Popup *done(const tessera::Plugin *plugin);   // popup.cpp: something happened, shown by a tap on `next`

}  // namespace esphome::recipes
