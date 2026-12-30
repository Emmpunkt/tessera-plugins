# Things you touch

Most tiles are read. This is for the ones somebody works: an alarm that is set, a desk that goes up, a sprinkler that starts. Here
**function goes first**. Whoever walks up to it has three questions, and the tile answers them in this order, without a word of help:

1. **How does it stand?** The value, huge: 07:00, 74 cm, 62 %.
2. **What does that mean for me?** Right under it, readable from where you stand: "in 7 h 40 min", "Stands since 10:15", "Full at 2:40".
3. **How do I change it?** The control is on the value or beside it, and takes one movement to the exact number.

**No illustration.** We made ten of these with the picture as the control: a sun pulled up over a sleeper, a boat growing under a printer's
nozzle. They charmed for a minute, and then stood between a person and seven o'clock. A drawing stays only when it is the control itself (a ring
that turns, a level that is pulled) or carries a figure (the time still to go, the course of a temperature). The beauty is in large
digits, equal gaps, one hue that says "on", and a control that answers under the finger.

When it is just a device beside the others, on or off with a level, do not design at all: give it Tessera's own look.

## First: what would the hand do?

Think of the movement that sets the value, then of the part that takes it.

| The hand | On glass | Good for |
|---|---|---|
| pulls something up or down | drag it, `Drags::UP_DOWN` | a desk, a blind, a charge limit, water in a glass |
| turns | drag round a middle, `Drags::ANY` | a kitchen timer, a clock's hand, a heat |
| pushes along | drag it, `Drags::ACROSS` | when something starts on a day's line, a dose, a dimmer |
| adds one step | a tap on the number's upper or lower half, or a key with + | cups, minutes, degrees |
| sets going, stops | a tap on the one large thing | a mower, a brew, a wash |
| picks one of a few | a tap on it, by its word, filled when chosen | the drink, the zone, the programme, the days by their letter |

The part that takes the movement may be plain: digits that are a wheel, a ring, a bar as wide as the tile, a real switch. A person knows
those from every phone, and that is worth more than a surprise. For what has no movement of its own, a key with a word or a well-known sign.

## The six rules

1. **It shows that it can be touched.** The part you take is the one with depth, the brightest, or has a grip (two short lines, a
   knob at its edge). What cannot be touched is flat. Then no word "drag" is needed.
2. **Large.** What is dragged takes a finger: `ui::mm(9)` at the least in both ways, better 12, also when what you see is a thin line.
   Two parts to touch are `ui::mm(2)` apart. On a cell of one by one there is one thing to do, and it is the whole tile.
3. **It answers at once, under the finger.** The thing moves with it, and the number that goes with it stands large and *not under the hand*:
   above it or beside it. Snap to values a person means (5 minutes, 5 %, a quarter of an hour), and click on each with
   `ui::detent`.
4. **It says what it will do before it does it.** "Ready at 7:00", "Stops at 80 %, around 2:40", not only 80. This line is the best thing
   you can give: it turns a setting into a promise.
5. **Until the finger lets go nothing is sent.** Then once. Draw what the finger says while it is down; paint from Home Assistant
   again after. When Home Assistant refuses, the thing goes back by itself (`tessera::wish`).
6. **What cannot be taken back asks one thing more.** Start of an oven, stop of a print, open of a valve for an hour: not a question in a
   popup, but a movement nobody makes by accident (pull to the end, hold, a second tap on the same key that now says "Stop print?"
   for four seconds). Off, pause and stop of something dangerous are always one tap.

## Where each thing lives

- **1x1**: a state and one tap: start, stop, one more. Nothing to drag: a cell is smaller than the movement.
- **2x1, 1x2**: the value, what it means, and one control: a switch, a key, or one drag along the tile's long side.
- **2x2 and larger**: the value set by the finger, what it means, the switch or the one key, and the choice people change most (the days, the zone).
- **A page**: the value very large, all its choices, what is planned, how it went.
- **The window**: everything that is set once a week (days, sound, names), and the steps back.

**A page is turned by a swipe from side to side.** A tile that takes that movement stops the page there. So a drag goes up and down where
it can (`Drags::UP_DOWN`: the swipe stays the page's), and a dial leaves free room beside it. A tap on the rest of the tile opens the window.

## States of something that works

Rest, asked (you touched it, the device has not answered), busy, done, cannot (the door is open, no water, offline). Each looks different
from two metres, not only in a small word:

- **Asked** is not busy: the value takes its new number, a little paler, until the device says so. Never a spinner.
- **Busy** shows how far, and when it is over as a time of the clock.
- **Done** is a moment: the word large ("Done", "Mown"), since when, until somebody taps.
- **Cannot** says what to do, in the hero's place: "Fill the water tank".

## The code

```cpp
// create(): the desk's top can be pulled; the swipe to the next page keeps working
ui::takes_drag(top_, tessera::Drags::UP_DOWN);
ui::takes_taps(sit_);

void on_drag(const tessera::Drag &d) override {
  using D = tessera::Drag;
  if (d.phase == D::DOWN) { held_ = true; start_ = shown_; return; }
  if (d.phase == D::LOST) { held_ = false; return paint(start_); }        // a swipe, or a touch too short to count: as if nothing happened
  if (d.phase == D::MOVE) {
    const int to = snapped(start_ + (d.from.y - d.at.y) * range_ / room_);
    ui::detent(d, to, low_, high_);                                      // clicks as it passes a step
    return paint(to);
  }
  held_ = false;                                                          // UP: once
  if (d.moved) tessera::wish(entity_, tessera::Wish::NUMBER, std::to_string(shown_));
}
void on_state(JsonObjectConst data) override {
  read(data);
  if (!held_) paint(value_);                                              // never under the finger
}
```

`d.at` and `d.from` are in the part's own pixels. **When the part itself moves with the finger, its pixels move too**: make an invisible part
that stands still over the whole way (`ui::block`, `LV_OPA_TRANSP`) and let that take the drag, or the thing trembles. Round a middle:
`atan2f(d.at.y - cy, d.at.x - cx)`, add up the differences between two moves (made smaller than half a turn), and the hand may go past twelve.

Paint little: a drag comes thirty times a second. Move and size objects, or invalidate only the strip that changed (`lv_obj_invalidate_area`);
a `Mask` is not drawn again during a drag on a screen without PSRAM. On a glass of ink a drag draws late: there the tap must do the work too.

See it before anybody else does: `drag:` in `preview.yaml` pulls the part on the bench and gives you the picture with the finger down
and the one after it let go (docs/PREVIEW.md, "A finger that drags").

## Something of the plugin's own: a timer, an alarm

- **It lives in the plugin, not in the tile.** The tile exists only while its page is on the glass. Keep the running thing in the `Plugin`, count in
  `on_interval` against `millis()` or the clock, and let every tile read it.
- **It survives a restart** when it stands in an ESPHome entity of `plugin.yaml` with `restore_value: true` (`number`, `switch`, `select`,
  `datetime`): Home Assistant sees it too, so an automation can wait for the alarm. Write it when the finger lets go, never during a drag:
  every write wears the flash.
- **It must be heard without the network.** The screen's own clock, its own speaker, its own sound file: an alarm that needs Home Assistant is no
  alarm. `tessera::audio::raise_volume` for its sound, `restore_volume` after.
- **When it goes off it takes the glass** (`show_popup`): the time large, one very large key for what a sleepy hand does (snooze), a small one for off.

## The critique of a thing you touch

1. Give it to somebody without a word. Where does their finger go first? There must be the thing itself.
2. Is there a value you can only set with more than three movements? Then its steps are too small or its way too short.
3. Put your own finger on it in the picture (a circle of `ui::mm(12)`). Do you still see the number?
4. What happens on a tap by accident, by a child, at night? Rule 6.
5. Cover the words. Does the drawing still say whether it is on, busy or done?
