# Coffee count

How many cups of coffee you have had today: a cup seen from above, with a layer of milk on it for every one of them.

## The idea

The drawing is the thing itself, and it counts (`design/scene.md`). A barista pours a tulip in layers, so the milk has one
layer for each cup of the day, and before the first one the cup stands there empty. The cup is the one thing on the tile
that is round and lit; everything else is flat (`design/character.md`, "One thing with depth, the rest flat"). The whole
card is a soft orange and the number is as large as its room lets it be. Every size is a composition of its own: words
beside the cup, words over it, or the number in one corner with the cup in the other.

## What to copy

- `Cup` in `cup.h`: a round, lit object as flat discs under two masks, one for all that is dark and one for the milk, in
  colours that are mixed from the screen's own. The same object at every size, and small beside its large self. A board
  without PSRAM has 16 KB for the masks of all tiles together: on a page full of cups the last one goes without its milk.
- `cup_shape.h`: how such a thing is worked out as numbers alone: a rim, a shadow, a bowl, a poured tulip.
- `Coffee::fit_hero`, `stand_hero` and `hang_hero` in `coffee_count.cpp`: one hero that is a number or a sentence
  (`Headline`), fitted to its room first and then set on a foot or under a top.
- `Coffee::free_of`: the largest round thing in one corner that stays free of words in the other.
- `Coffee::longest`: the same fact in three lengths, and the longest that fits.
- `Coffee::day`: a line of hours with the thing at each moment, its words never past the ends.

## Data

Made up. The five cups, their hours and yesterday's four stand at the top of `coffee_count.cpp`; the tile does not count
your own cups. In a plugin with data they come in `on_state`, from a counter in Home Assistant or a coffee machine.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **Coffee today** tile from the library's Plugins group. A larger tile shows more: when the last cup
   was, how today compares with yesterday, and on a page the whole day with a cup at the hour of each.
