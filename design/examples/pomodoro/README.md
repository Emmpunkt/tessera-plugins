# Pomodoro

Work for 25 minutes and rest for 5: a tomato that ripens from its foot while you work, and a slice of it to eat in the break.

## The idea

A timer is a number that shrinks, so the drawing is what grows: the tomato is green when you start and red when the time is
up, and the break eats the slice, a chamber for each fifth of it. The colour is the value, not a decoration
("Colour" in `design/data.md`), and the one round, lit thing on a plain card (`design/character.md`). The number stays the hero on
every size and the fruit takes what the shape of the tile allows. Four sessions make a round: four tomatoes on a vine. The
drawing moves once a minute, and only the last minute counts its seconds ("Changing without a flicker" in `design/lvgl.md`).

## What to copy

- `Bands` in `bands.h`: a mask whose colour changes over its height as you like it: a fruit that ripens, a glass that
  fills, a sky at dusk.
- `Picture::of` in `fruit_view.h`: one drawing that every tile on the screen shares when it has the same size.
- `over_grid` in `fruit.h`: heavy shading worked out on a coarse grid and filled in between, with edges that stay sharp.
- `WholeFruit::plain`: the same thing in seven strokes, for a board whose memory for masks is spent.
- `Fruits::InFront` in `face.h`: a window or a popup that takes that memory from the tiles behind it, and gives it back.
- `Face`: one class that draws both the tile and its window, and says which key a finger touched.
- `Timer` in `timer.h`: a clock that knows nothing of the glass, so every tile, the window and the top bar show the same one.

## Data

None. The timer runs on the screen itself: no Home Assistant entity, no internet service. The minutes in the pictures come
from `data` in `preview.yaml`, which shows the timer at one moment. After a restart of the screen it stands at the beginning.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **Pomodoro** tile from the library's Plugins group. A larger tile also shows the four sessions of a
   round, and has keys.
3. Other lengths? Set **Session**, **Break** and **Long break** in the inspector.

## Using it

- **A tap starts it.** While it runs, a tap opens the window with **Pause**, **Stop** and **Break**, so a hand that brushes
  past does not stop it. A tile with keys has them there.
- **The break starts by itself** when the session is over. The next session waits for you, and a round that is left alone
  for two hours starts again at one.
- **When the time is up** the screen lights and says so. Turn that off with **Popup when the time is up**, in the plugin's
  settings or on the screen's own settings page.
- **No sound.** In Tessera's **Events**, "The time is up" starts an automation: play a chime, turn on a lamp.
- **In the top bar**: add **Time left** to see it on every page.
