"""Stand up: how long you sit, when to get up, and a tap that says you did.

The two times and the switch of the popup are ESPHome entities of plugin.yaml; this component reads them. register_plugin()
takes the id, version, tile memory and the screen's texts from the manifest and translations/ beside this folder.
"""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import number, smart_display, switch
from esphome.const import CONF_ID

DEPENDENCIES = ["smart_display"]

CONF_SIT = "sit"
CONF_STAND = "stand"
CONF_POPUP = "popup"

stand_up_ns = cg.esphome_ns.namespace("stand_up")
StandUp = stand_up_ns.class_("StandUp", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(StandUp),
        cv.Required(CONF_SIT): cv.use_id(number.Number),
        cv.Required(CONF_STAND): cv.use_id(number.Number),
        cv.Required(CONF_POPUP): cv.use_id(switch.Switch),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)
    cg.add(var.set_sit(await cg.get_variable(config[CONF_SIT])))
    cg.add(var.set_stand(await cg.get_variable(config[CONF_STAND])))
    cg.add(var.set_popup(await cg.get_variable(config[CONF_POPUP])))
