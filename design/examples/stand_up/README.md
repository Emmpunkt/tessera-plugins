# Stand up

Somebody sits at a desk on your wall and sinks lower with every minute you sit, until their head lies on it and the tile turns
orange: time to stand up.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **Stand up** tile from the library's Plugins group.
3. Sit down and tap the tile. It counts, 45 minutes to begin with, and asks you to stand up.
4. Get up and tap again. For five minutes it shows a stretch, another one each minute; then it counts again by itself.

A second tap within 20 seconds takes a tap back. The two times and the popup are in the plugin's settings, in Home Assistant, and on
the screen itself.

## The idea

The time you sit is not a number that goes down but a back that bends. That is the guide's "Let the thing carry the time": the first
minute, the last and one between are three poses, and the code draws every pose between them. "The thing stays where it is": the
person, the chair and the desk have one size and one place while you sit and when it is time, and the words get what is left. "Give
the great moment its own picture": only then is the card orange. Name and number are one sentence, "Stand up in 18 min", and there is
one tap, which says what you just did.

## What to copy

- `outline.h`: a silhouette out of a few limbs with a thickness, melted into one smooth shape and drawn at any size. For a person, an
  animal, a tree, a tool.
- `person.h`: such a shape written down as numbers, and `sitting()`: how to go from one pose to the next with one value.
- `figure.h`: several shapes in one drawing, each worked out only when it changed: masks, or strips on a board without PSRAM, so the words keep the memory.
- `hero.h`: a number that gets a size larger because its unit steps aside: smaller beside it, or as the first word of the line under it.
- `today.h`: a day as a line of long and short pieces, where a short one never disappears.
- `desk.h`: a clock that lives in the plugin and not in the tile, so it runs on every page. No drawing in it, so it can be tested alone.
- `plugin.cpp`: keeping something after a restart (`remember`), and a popup only when the tile is not in sight (`on_interval`).
- `say()` in `stand_up.cpp`: all the words of the tile in one place, before any layout is chosen.

## Data

There is none from outside. The screen counts by itself from your taps: no Home Assistant entity, no internet. The day is kept on the
screen, so it goes on after a restart. The days in `preview.yaml` are made up.

## Good to know

- When the tile is on another page, or the screen sleeps, a popup comes instead, with a key for five minutes more.
- When nobody taps it asks three times, ten minutes apart, and then takes it that you left.
