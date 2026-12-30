"""Pomodoro: a timer that runs on the screen itself, on a tile, in a window and in the top bar (pomodoro.cpp).

The switch that lets it show a popup when the time is up is an entity of plugin.yaml. register_plugin() takes the id,
version, tile memory and the screen's texts from the manifest and translations/ beside this folder.
"""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import smart_display, switch
from esphome.const import CONF_ID

DEPENDENCIES = ["smart_display"]

CONF_POPUP = "popup"

pomodoro_ns = cg.esphome_ns.namespace("pomodoro")
Pomodoro = pomodoro_ns.class_("Pomodoro", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(Pomodoro),
        cv.Required(CONF_POPUP): cv.use_id(switch.Switch),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)
    cg.add(var.set_popup(await cg.get_variable(config[CONF_POPUP])))
