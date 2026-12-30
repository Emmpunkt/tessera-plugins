# Slept well

Everybody at home is a letter Z: wide and heavy after a long quiet night, narrow and crumpled after a bad one.

## The idea

- Letters can be the data. Four Zs are one word, that word is the hero, and the bad night breaks it: nobody has to read a number
  (`design/character.md`, "The world").
- Width is the hours, weight and folds are how often somebody woke up, and only the bad night has another colour
  (`design/SKILL.md`, "One hue").
- No moon, no stars, no bed: the world is a type poster, flat, with one colour from edge to edge.
- Each size has a layout of its own, and none of them makes a Z much wider than high, which would read as an N.
- The morning all slept well has its own picture: the same poster in yellow. Before the first night the letters are empty.

## Set up

1. This is an example to read and to copy from. To see it, run the bench on this folder (`docs/PREVIEW.md`).

## What to copy

- `zed.h`: a shape worked out from numbers, as a mask where there is memory and as strips on a board without PSRAM.
- `Paper` in `slept_well.cpp`: a whole card in a colour mixed for each look, with the words as its children.
- `widths()`: a row shared out by value, in which every column is still as wide as its name.
- `lay()` and `beside()`: a layout chosen by what fits, not by the number of cells.

## Data

Made up, in `preview.yaml`: for each person a name, the minutes slept and how often they woke up. In a plugin of your own these come from
the sleep sensors Home Assistant has of a watch, a ring or a mat under the bed.
