# Beer o'clock

How long until you may have a beer: a mug that fills through the afternoon, from noon to five, and at five its foam stands over the rim.

## The idea

The thing carries the time: the mug is the clock, so the number only has to say how long is left. A level has one reading
point, and here that is the top of the foam; the mark and the hours beside the glass all stand on it. The great moment has its own picture:
at beer o'clock the card takes the colour of beer and the number makes way for "Now". All three are rules of
[design/scene.md](../../scene.md), and the glass is the "one thing with depth" of [design/character.md](../../character.md): nothing else on the tile has a shadow.

## What to copy

- `Mug::lager` and `Mug::walls` in `mug.h`: a round thing seen from the side as plain rectangles in columns. It costs no memory at all.
- `foam.h`: a soft, lit shape as two functions of x and y, `cover` for what is there and `shade` for how dark it is, each put in a mask once.
- `Mug::mounds` and `Mug::bow`: the plain forms of the foam and the handle, for a board whose memory for masks is taken.
- `Mug::surface`: one function for where a value stands, used by the foam, the marks in the glass and the hours beside it.
- `BeerTile::flat` in `beer_oclock.cpp`: a number with its unit beside it or under it, whichever makes the number larger.

## Data

Made up: it is always 48 minutes to five, `LEFT` in `beer_oclock.cpp`. A tile that gets `left` shows that; `preview.yaml` shows beer
o'clock itself with `left: 0`. A real one takes it from the screen's clock in `on_tick()`.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **Beer o'clock** tile from the library's Plugins group, at any size from one cell to the whole page.
