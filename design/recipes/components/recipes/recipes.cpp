#include "recipes.h"

namespace esphome::recipes {

void Recipes::setup() {
  add_tile("course", [this]() { return course(this); });
  add_tile("hours", [this]() { return hours(this); });
  add_tile("gauge", [this]() { return gauge(this); });
  add_tile("next", [this]() { return next(this); });
  add_card("window", [this]() { return window(this); });
  add_tile("week", [this]() { return week(this); });
  add_tile("sky", [this]() { return sky(this); });
  add_tile("words", [this]() { return words(this); });
  add_tile("route", [this]() { return route(this); });
}

}  // namespace esphome::recipes
