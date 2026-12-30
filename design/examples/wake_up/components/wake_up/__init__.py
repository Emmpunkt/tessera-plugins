"""Wake up: an alarm clock that runs on the screen itself (wake_up.cpp).

Each alarm is three entities of plugin.yaml (its time, its days, its switch), so it is kept over a restart and Home Assistant shows it. The speaker is optional: parts/aloud.yaml gives it on a board that has one, and only then the sounds are built in.
register_plugin() takes the id, version, tile memory and the screen's texts from the manifest and translations/ beside this folder.
"""
from pathlib import Path

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import datetime, number, smart_display, speaker, switch, text, text_sensor
from esphome.const import CONF_ID, CONF_TIME

DEPENDENCIES = ["smart_display"]

CONF_ALARMS = "alarms"
CONF_DAYS = "days"
CONF_ACTIVE = "active"
CONF_SNOOZE = "snooze"
CONF_VOLUME = "volume"
CONF_NEXT = "next_alarm"
CONF_SPEAKER = "speaker"
SOFT = Path(__file__).parent / "sounds" / "soft.wav"
FULL = Path(__file__).parent / "sounds" / "full.wav"

wake_up_ns = cg.esphome_ns.namespace("wake_up")
WakeUp = wake_up_ns.class_("WakeUp", cg.Component)


ALARM = cv.Schema(
    {
        cv.Required(CONF_TIME): cv.use_id(datetime.TimeEntity),
        cv.Required(CONF_DAYS): cv.use_id(text.Text),
        cv.Required(CONF_ACTIVE): cv.use_id(switch.Switch),
    }
)


def check_sounds(config):
    if CONF_SPEAKER in config:
        smart_display.read_sound(SOFT)
        smart_display.read_sound(FULL)
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(WakeUp),
            cv.Required(CONF_ALARMS): cv.All([ALARM], cv.Length(min=3, max=3)),
            cv.Required(CONF_SNOOZE): cv.use_id(number.Number),
            cv.Required(CONF_VOLUME): cv.use_id(number.Number),
            cv.Required(CONF_NEXT): cv.use_id(text_sensor.TextSensor),
            cv.Optional(CONF_SPEAKER): cv.use_id(speaker.Speaker),
        }
    ).extend(cv.COMPONENT_SCHEMA),
    check_sounds,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)
    for i, alarm in enumerate(config[CONF_ALARMS]):
        entities = [await cg.get_variable(alarm[key]) for key in (CONF_TIME, CONF_DAYS, CONF_ACTIVE)]
        cg.add(var.set_alarm(i, *entities))
    cg.add(var.set_snooze(await cg.get_variable(config[CONF_SNOOZE])))
    cg.add(var.set_volume(await cg.get_variable(config[CONF_VOLUME])))
    cg.add(var.set_next(await cg.get_variable(config[CONF_NEXT])))
    if CONF_SPEAKER in config:
        cg.add(var.set_speaker(await cg.get_variable(config[CONF_SPEAKER])))
        cg.add(var.set_sounds(smart_display.sound(config[CONF_ID], "soft", SOFT), smart_display.sound(config[CONF_ID], "full", FULL)))
