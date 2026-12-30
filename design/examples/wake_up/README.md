# Alarm clock

The time as large as the tile allows, how long you still have right under it, and the time itself is what you turn to set it.

## The idea

An alarm is worked half asleep, so function goes first ("Sets it" in `design/character.md`): the hour and the minutes are two wheels
you turn on the tile itself ("The hand" in `design/touch.md`), under them stands what you want to know in bed, "in 7 h 40 min", and
on and off is the switch of Tessera's own tiles. One hue, for what is on; off, the time is grey. No picture: there is nothing to know
that a figure does not say. When it rings there is one time and two keys, and whatever else a sleepy hand hits snoozes.

## What to copy

- `Wheel` in `parts.h` with `Face::drag` in `face.cpp`: a number a finger turns, with its neighbours over and under it, a click for
  every step, and a tap on a neighbour for one step.
- `Switch` in `parts.h`: the switch of Tessera's own wide tiles, for a tile that has more than a switch.
- `Bell` and `Week` in `alarms.h`: alarms without a screen: the change to summer time, a restart just before it rings, a snooze while
  a second alarm comes, and one nobody turns off.
- `Ringing` in `ring.h`: a popup in which every tap that is not Stop is a snooze.
- `parts/aloud.yaml` and `WakeUp::sound`: a sound that grows, as an optional part, so the plugin builds on a board without a speaker.

## Data

None from outside: the alarms are entities of the screen itself, so they ring without a network and without Home Assistant. The screen
needs its clock, which it gets from Home Assistant or the network after a start. The pictures come from `data` in `preview.yaml`. It has
not been tried on a real screen yet, nor heard on a real speaker.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **Alarm clock** tile from the library's Plugins group.
3. Turn an alarm on. On a screen with a speaker, tap **Hear it** in the window or in the screen's Settings to know how loud it gets.

## Using it

- **Set the time**: put a finger on the hour or the minutes and go up or down; let go and it is set and on. A tap on the upper or lower
  half is one step. Minutes go by five.
- **On and off** is the switch; on the smallest tile a tap anywhere.
- **Days**: tap them. None chosen is once.
- **More alarms**, up to three: on a page and in the window. A tap on a tile, beside the wheels and the keys, opens the window; every
  screen can set the days there.
- **Skip tomorrow** leaves out one morning and rings again after it.
- **When it rings**: **Snooze** or anywhere on the glass, and it comes back; **Stop** ends it. Nobody there: it snoozes by itself after
  five minutes and gives up after an hour.
- **Without a speaker** the screen lights up and shows the time, and says so where you set the alarm.
- **In Home Assistant** each alarm is a time, its days (`1111100` is Monday to Friday) and a switch. **Next alarm** is a moment an
  automation can wait for, and in Tessera's **Events** are "An alarm rings" and "An alarm is stopped".
- **In the top bar**: add **Next alarm** to see it on every page.
