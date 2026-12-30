# Desk height

How high your standing desk is, how long you have been standing, and one touch to your other height.

## The idea

Whoever walks up to a desk wants to know how it stands and to change it. So the height is as large as it goes, and under it what it
means: "Standing for 25 min", "Stood 2 h 10 min today". Your two heights are two keys with their numbers on them, and the one the
desk stands at is filled. For any other height there is one plain bar: pull its grip, and the number says where the desk would go and
in how many seconds. On a page the minutes you stood in each hour stand under it.

A desk can crush something, so nothing moves by accident: a pull counts from half a second and two centimetres, a key asks for a
second tap, and any touch while it moves stops it.

## Set up

1. Add the desk to Home Assistant: an IKEA Idasen or a Linak desk with the integration IKEA Idasen Desk, a Jarvis, an Uplift or
   another desk with an ESPHome controller.
2. Add the tile and choose the desk: its cover, or the number of its height. With a number, choose the sensor of the real height as
   well: without it the tile could not stop the desk, so it does nothing.
3. For an Idasen, choose its height sensor as "Real height" too. Home Assistant keeps that sensor switched off at first; turn it on
   in the desk's device page. Without it the height is worked out from the position, between "Lowest" and "Highest", and the time you
   stood today stays away.
4. Tap the height, and set the two heights you sit and stand at in the window that opens.

| On the glass | What it does |
|---|---|
| Sit, Stand, and the same key again | The desk goes to that height |
| Pull the grip | It goes there when you let go. It falls into your own two heights when it is near |
| Tap the bar, tap again | It goes to that height |
| Any touch while it moves | Stops it |
| Tap the height | Opens your heights |
| A tile without keys | Tap, tap again: the other height |

## What to copy

- `height_bar.h`: a value, where it goes and its marks in one bar, with a grip a finger finds.
- `desk.h`: a thing that takes time and may stop halfway, kept in the plugin so it outlives a turned page. It learns how fast the
  desk is, and tells a desk that arrived from one that something stopped.
- `on_drag` in `desk_height.cpp`: the four phases, with a stop at the first touch and a pull that has to be meant.
- `ask_today` and `on_message`: how long something was so today, counted from Home Assistant's statistics instead of kept here, so a
  screen that restarts loses nothing.

## Data

The desk is an entity of Home Assistant: a `cover` with a position (written for `idasen_desk`, which Linak desks use as well), or a
`number` or `input_number` of the height in centimetres, inches, metres or millimetres (written for ESPHome standing desk
components). A desk with a number has no stop of its own; the plugin sends it to the height it has at that moment. It was not
tried on a real desk: try the stop first. The time you stood counts every five minutes in which the sensor of the height was on
average nearer to standing than to sitting; that sensor needs a state class, as the Idasen's has. The two heights live in the screen, as
two numbers Home Assistant sees too. The desks and the day in the pictures are made up.
