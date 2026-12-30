# Tessera's own look

A lamp, a lock and a blind on a Tessera screen all look alike: an icon in a circle, the name, a line under it, sometimes one
control. This chapter gives a plugin's tile exactly that look, so nobody can tell the mower from the lamp beside it.

**Take it** when a person wants a device that Tessera has no tile for beside the ones it has (a mower, a valve, a feeder, an
oven), when they ask that it fits or is compatible, and when they name a device to work and say nothing about design.
**Leave it** when they want something to look at: weather, a price, a match, the moon. That is [scene.md](scene.md) and
[character.md](character.md). **Never both on one tile**: no drawing beside the circle, no second hue, no larger icon. A tile that
is nearly the same as its neighbour looks broken; one that is the same looks as if it always belonged there.

`native.h` draws it ([device/components/device/native.h](device/components/device/native.h)): copy it whole into your plugin. It
works out every size, gap, font and colour as Tessera does. Set none of them yourself.
[device/](device) is a whole plugin with it, a robot mower in one short file.

## Which size shows what

| Size | What stands there | Its control |
|---|---|---|
| 1x1 | The circle, the name and the line beside it; on a cell that is high enough under it, in the middle | None. The tile is the key |
| 2x1 | The same at the left | At the right, over the second cell |
| Taller, a switch or none | A large circle, the name large, the line under it | None. The whole tile is the switch |
| Taller, keys, - and +, or a slider | The head at the top left, its value large in the middle | On the foot |
| The page | As a taller tile, with the largest keys; with no control the circle in the middle, very large | On the foot |

A device that is unavailable has no control on any size: its circle goes grey and the line says so. `native.h` does that.

## Which control

One, and the one a person uses every day. The rest is for the window.

- **`toggle()`**: it is on or off and nothing else.
- **`keys(n)`**: it does things: start, pause, home. Two is better than three. The first key is what a person does next, so its
  icon changes (play, then pause). A key that makes no sense now is `enabled = false`: it stays in its place, faded.
- **`stepper("100 %")`**: a number set in steps: degrees, portions, minutes. Give it the longest text it can ever show.
- **`slider()`**: a share of something, where the exact number matters less than about how much.

What a finger asks shows at once and goes back when Home Assistant refuses (`tessera::wish`, [touch.md](touch.md)). A tap beside the
control does what a tap on 1x1 does, or opens the window: the same on every size. Never let a tap by accident start an oven or open a
valve: there it opens the window.

## The words

The name is the person's own (`context.name`, else Home Assistant's `name`). The line is **one or two words for the state**, as Tessera
says it: `On`, `Off`, `Docked`, `Mowing`, `50%`. With a number that matters: `Mowing · 64%`. No sentence, no label ("State:"), no name
again, and never Home Assistant's raw word (`start_mowing`). Offline is `Unavailable`. Put them in `translations/`.

## The icon and the hue

The icon is the device, not what it does: `robot-mower`, not a play sign, and it does not change with the state. Take it from
[icon-set.md](icon-set.md). The hue is that of the kind of device, a constant of `theme::ha`; what Tessera's own tiles have:

| Hue | For |
|---|---|
| `AMBER` | what is simply on: a switch, a plug, a lamp, a timer, an oven's light |
| `TEAL` | a robot at work, numbers and percentages |
| `CYAN` / `BLUE` | air and fans / water, cooling, drying, and whatever has no hue of its own |
| `DEEP_ORANGE` | heat: an oven, a heater, a kettle |
| `PURPLE` / `INDIGO` | what opens and closes, and scenes / a choice out of a list |
| `LIGHT_BLUE` / `GREEN` | sound and picture / safe: locked, at home, charged |

- **`ON`** is the hue. **`OFF`** is grey, and so are docked, idle and paused: at rest is not a colour.
- **`BUSY`** is orange: on its way between two states (locking, opening).
- **`ATTENTION`** is red: somebody has to go there. Not for a warning that can wait.
- **`UNAVAILABLE`** is grey without a control.

## The window behind it

Tessera's own windows stand on the page's ground, in white blocks (`ui::block(parent, theme::CARD)`), from the top:

1. **How it is**: one block, the state in `HEADLINE` and one line in `MUTED` under it ("Mowing", "64% · back at 15:20").
2. **The keys**: one row under it, `ui::mm(9)` high or more, with their words on them. The main one is the widest and filled with
   `theme::ACCENT` ("Start mowing"), the others are `CARD` with `INK` ("Dock"). Tessera's windows have this blue on every device.
3. **One choice** if there is one, on one track in a block of its own (a mode, a power): [windows.md](windows.md), "Keys".

Nothing else: the name is in the bar, and what is set once a year stays in Home Assistant. No window at all when the tile already does
everything; `device/` has none.

## One device, from start to end

1. Look the entity up in Home Assistant (Developer tools, States): its domain, its states, its attributes, and its actions.
2. Copy `design/device` to `plugins/<your id>` and change the id in the folder names, `plugin.yaml`, the manifest and the namespace.
3. The manifest: `domains`, the `attributes` you read, every action you send under `permissions.home_assistant_actions`, and the icon.
4. `create()`: the icon, the hue, the control. `on_state()`: a row per state with its word and `ON`, `OFF`, `BUSY` or `ATTENTION`;
   whatever you do not know is `UNAVAILABLE`. `on_tap()`: `hit()` says which key, and one action for each.
5. `preview.yaml`: each state once on 2x1, and one of them on every size. Then `tools/check.py`, the bench, and [critique.md](critique.md).
6. Put it on a page beside a lamp and a switch. If you can point at yours, something was set by hand: take it out.
