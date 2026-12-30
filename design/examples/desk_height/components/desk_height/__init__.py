"""Desk height: the ESPHome side. The two heights somebody works at are number entities of plugin.yaml, handed over here."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import number, smart_display
from esphome.const import CONF_ID

DEPENDENCIES = ["smart_display"]

desk_height_ns = cg.esphome_ns.namespace("desk_height")
DeskHeight = desk_height_ns.class_("DeskHeight", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(DeskHeight),
        cv.Required("sitting"): cv.use_id(number.Number),
        cv.Required("standing"): cv.use_id(number.Number),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)
    cg.add(var.set_sitting(await cg.get_variable(config["sitting"])))
    cg.add(var.set_standing(await cg.get_variable(config["standing"])))
