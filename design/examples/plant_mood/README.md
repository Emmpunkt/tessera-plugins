# Plant mood

Your plant on the wall, as it feels: it stands up and flowers while it is well, and hangs its leaves over its pot when it needs water.

## The idea

A plant already says how it is, so the tile is the plant and no meter beside it. One number, how wet the soil is, bends every
leaf, fills the pot with blue and turns the card from green to the orange of dry. The word only says what you saw. It shows
"the thing itself" and "the thing stays where it is" of [design/scene.md](../../scene.md), and "one thing with depth" of
[design/character.md](../../character.md): the pot is round, the leaves are flat tones of one ink.

## What to copy

- `lily.h`: a living thing worked out from one number. Its leaves are a table of angles, each with where it points when the plant hangs.
- `canvas.h`: flat shapes with smooth edges and a tone each, one over the other in one mask. Depth for the memory of one picture.
- `Plant::grow` in `plant.h`: takes the largest of a few poses that fits a room, and has a plain form for a board without memory for it.
- `Plant::pot`: a round thing in two colours, by drawing the whole twice and clipping it.
- `MoodTile::lay` in `plant_mood.cpp`: a layout of its own for every shape of tile.

## Data

Made up: `Care` in `plant_mood.cpp` is a plant whose soil is 62 % wet. A tile that gets `water`, `light` and `room` shows those, as the dry
plant of `preview.yaml` does. A real plugin takes them from a moisture sensor of Home Assistant.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **Plant mood** tile from the library's Plugins group, at any size from one cell to the whole page.
