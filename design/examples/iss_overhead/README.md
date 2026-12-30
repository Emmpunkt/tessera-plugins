# ISS overhead

How far the International Space Station is from your house: the globe at night with your house on its edge and the station on its way round. When it flies over, the tile says **Look up**, and where.

## The idea

The picture is the proof of the number: the house and the station stand as far apart on the globe as they are. The camera is
found and not set per size: the words come first, and it takes the largest globe that hangs clear of them. When the
great moment comes the scene changes with it, down to the horizon. Those are rules of [design/scene.md](../../scene.md); the globe
is the one thing with depth of [design/character.md](../../character.md), and the house and the station lie flat in front of it.

## What to copy

- `Camera::look` in `camera.h`: try from large to small until everything has room. Works for any picture that shares its card with words.
- `Falloff` in `scene.h`: glowing air in one colour, from a table of how light fades with distance.
- `Scene::air`: what is slow is asked every fourth pixel and drawn out between; what must be sharp is cut after that.
- `Figure` in `figures.h`: a small shape from one function, at any size and angle, as a mask or as strips.
- `Night::star`: a sky that keeps clear of the words, of the round corners and of what hangs in it.
- `Overhead::on_tick`: the number every second, the picture only when it would look different.

## Data

Made up: the station starts over the Bay of Bengal, or where `lat`, `lon` and `north` say, and flies on from there as the real one
does (`flight.h`). The house is in the middle of the Netherlands. A real plugin fetches where the station is and gives it to `on_state()`.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **ISS** tile from the library's Plugins group, at any size from one cell to the whole page.
