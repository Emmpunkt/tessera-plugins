# Kitchen timer

The time left, large enough to read from the stove, and the line under it that empties is what you slide to set it.

## The idea

A timer is worked with wet hands and read from a distance, so function goes first ("Sets it" in `design/character.md`): the time left is
as large as the tile allows, the moment it is ready stands right under it, and nothing is drawn that is not a number or a control. One
line, or on a page one ring, does two things: it empties with the time, and a finger takes it along to set another
("The hand" in `design/touch.md`). The keys are always in the same place: 1, 5 and 10 minutes at rest, Pause and Stop while it runs.
Everything a finger can slide a tap can do as well.

## What to copy

- `Digits` in `parts.h`: a running time of which only the digits that change are drawn, and whose colon stands still.
- `minutes_at` in `timers.h`: a scale in minutes at first and in fives later, so one stroke reaches from 1 minute to 90.
- `Face::drag` in `face.cpp`: one finger for a line and for a ring; a ring is added up from the way the finger went.
- `Timer` and `Moment` in `timers.h`: a timer that goes on counting after its end, so the tile can say since when it is ready.
- `parts/aloud.yaml` and `KitchenTimer::on_interval`: a bell as an optional part, so the plugin builds on a board without a speaker.

## Data

None. The timers run on the screen itself: no Home Assistant entity, no internet service. The pictures come from `data` in
`preview.yaml`. It has not been tried on a real screen yet, nor heard on a real speaker.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **Kitchen timer** tile from the library's Plugins group.

## Using it

- **Start**: tap 1, 5 or 10 min, or slide the line (on a page, turn the ring) and let go. A tap on the time starts what you chose last;
  so does a tap on the smallest tile.
- **While it runs** slide it further for more time, or all the way back to stop. **Pause** and **Stop** are the keys.
- **A second timer**: tap **Second timer**. The one that is ready first is the large one; a tap on the small one swaps them.
- **When it is ready** the screen lights, the bell rings and a popup asks: **1 more min** or **Stop**.
- **After a restart** of the screen the timers go on.
- **In Home Assistant**: in Tessera's **Events**, "It is ready" starts an automation, with the minutes it was set to.
- **In the top bar**: add **Time left** to see it on every page.
