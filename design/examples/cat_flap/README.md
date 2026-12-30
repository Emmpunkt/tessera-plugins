# Cat flap

Is the cat in or out: she sits on her fence in front of the moon, by day in front of the sun, or she sleeps in her basket.

## The idea

The state changes the scene, and not a badge: a night, a blue day or a warm room, and the cat where she is. You know it
before you read the word. A silhouette is cut out of the light behind it, so it is one mask in one colour. Both are in
[design/scene.md](../../scene.md) and [design/character.md](../../character.md); of the latter is also "one thing with depth": the moon
is a little round, the cat, the fence, the sun and the basket are flat.

## What to copy

- `outline.h`: any shape from a few curves. `Cover` turns its edge into how much of a pixel it covers, for a `Mask` as well as for `Strips`.
- `Scene::round` in `scene.h`: the light first, then the silhouette taken out of it with `Mask::change`.
- `Scene::moon`: soft shades worked out for one pixel in many. A thirtieth of the work, and nobody sees it.
- `Scene::field`: the same stars at every paint, none of them near a letter.
- `CatTile::day` in `cat_flap.cpp`: a day as one line, with what is over, what is still to come, and the hours that count.
- `cat.h`: how such a shape is written down. Every ear, cheek and hip is a curve of its own.

## Data

Made up: `Cat` in `cat_flap.cpp` is Miso, out since 21:10. A tile that gets `out`, `since`, `turns`, `now` and `trips` (minutes since
midnight) shows those, as Nala and Pip of `preview.yaml` do. A real plugin fills them from the sensor of a cat flap and its history.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **Cat flap** tile from the library's Plugins group, at any size from one cell to the whole page. Name it after your cat.
