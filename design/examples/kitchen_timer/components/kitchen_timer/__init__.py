"""Kitchen timer: two timers that run on the screen itself (kitchen_timer.cpp).

The speaker is optional: parts/aloud.yaml gives it on a board that has one, and only then the bell is built in. register_plugin()
takes the id, version, tile memory and the screen's texts from the manifest and translations/ beside this folder.
"""
from pathlib import Path

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import smart_display, speaker
from esphome.const import CONF_ID

DEPENDENCIES = ["smart_display"]

CONF_SPEAKER = "speaker"
DING = Path(__file__).parent / "sounds" / "ding.wav"

kitchen_timer_ns = cg.esphome_ns.namespace("kitchen_timer")
KitchenTimer = kitchen_timer_ns.class_("KitchenTimer", cg.Component)


def check_ding(config):
    if CONF_SPEAKER in config:
        smart_display.read_sound(DING)
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(KitchenTimer),
            cv.Optional(CONF_SPEAKER): cv.use_id(speaker.Speaker),
        }
    ).extend(cv.COMPONENT_SCHEMA),
    check_ding,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)
    if CONF_SPEAKER in config:
        cg.add(var.set_speaker(await cg.get_variable(config[CONF_SPEAKER])))
        cg.add(var.set_ding(smart_display.sound(config[CONF_ID], "ding", DING)))
