# Bathroom free

The bathroom door at the end of the landing. Open, its light falls over the whole floor and the word FREE lies in it; shut, there is
a line of light under it with two feet in it, and after a quarter of an hour the cat waits too.

## The idea

- It is how everybody at home already sees it: the thing itself, not an icon of it (`design/scene.md`).
- How much of the card is light is the answer. Light or dark is read from across the room, before the word.
- The word is part of the picture: it lies on the floor in the same perspective as the light (`design/character.md`, "Letters and
  colour").
- A film poster in flat colours. On a low tile the card's edge cuts the door off, and it is still the same landing.
- One joke, and only when it is true: the cat comes when it takes long.
- It never says who is in there.

## Set up

1. This is an example to read and to copy from. To see it, run the bench on this folder (`docs/PREVIEW.md`).

## What to copy

- `floor_word.h`: a word that lies on a floor, for a road, a stage, a pitch.
- `Landing::lit()` and the lines that use it in `lay()`: the light and the word from one rule, so the letters never leave the light.
- `Landing::band()`: two grounds on one card that both keep its round corners.
- `ground_` in `bathroom_free.cpp`: a line of words on a drawing with a ground of its own, so the bench can tell that it is read.
- `cat.h`: a silhouette put together from a few ovals and lines, for `Strips`, which take no picture's memory.

## Data

Made up, in `preview.yaml`: whether it is taken, and for how many minutes. In a plugin of your own these come from a presence sensor in the
bathroom, or from its light.
