import esphome.codegen as cg
from esphome.components import audio, microphone
import esphome.config_validation as cv
from esphome.const import (
    CONF_ID,
    CONF_MICROPHONE,
    CONF_MODE,
    CONF_SAMPLE_RATE,
)
from esphome.types import ConfigType

from .. import mic_mixer_ns

CODEOWNERS = ["@MattiaBasso"]
AUTO_LOAD = ["audio"]
DEPENDENCIES = ["microphone"]

MicMixerMicrophone = mic_mixer_ns.class_(
    "MicMixerMicrophone", cg.Component, microphone.Microphone
)

MixMode = mic_mixer_ns.enum("MixMode")
MIX_MODES = {
    "average": MixMode.MIX_MODE_AVERAGE,
    "left": MixMode.MIX_MODE_LEFT,
    "right": MixMode.MIX_MODE_RIGHT,
}


def _set_stream_limits(config: ConfigType) -> ConfigType:
    # Always 16-bit mono at the source's sample rate (checked against the source in FINAL_VALIDATE_SCHEMA)
    audio.set_stream_limits(
        min_bits_per_sample=16,
        max_bits_per_sample=16,
        min_channels=1,
        max_channels=1,
        min_sample_rate=config[CONF_SAMPLE_RATE],
        max_sample_rate=config[CONF_SAMPLE_RATE],
    )(config)
    return config


CONFIG_SCHEMA = cv.All(
    microphone.MICROPHONE_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(MicMixerMicrophone),
            # The two channels to mix: channel 0 of the source is "left", channel 1 is "right"
            cv.Required(CONF_MICROPHONE): microphone.microphone_source_schema(
                min_bits_per_sample=16,
                max_bits_per_sample=16,
                min_channels=2,
                max_channels=2,
            ),
            # Initial mode; can be changed at runtime with set_mode()
            cv.Optional(CONF_MODE, default="average"): cv.enum(MIX_MODES, lower=True),
            # Must match the source microphone; declared here so that the components using this microphone can
            # validate it
            cv.Optional(CONF_SAMPLE_RATE, default=16000): cv.int_range(8000, 48000),
        }
    ).extend(cv.COMPONENT_SCHEMA),
    _set_stream_limits,
)


def _final_validate(config: ConfigType) -> ConfigType:
    microphone.final_validate_microphone_source_schema(
        "mic_mixer", sample_rate=config[CONF_SAMPLE_RATE]
    )(config[CONF_MICROPHONE])
    return config


FINAL_VALIDATE_SCHEMA = _final_validate


async def to_code(config: ConfigType) -> None:
    mic_source = await microphone.microphone_source_to_code(config[CONF_MICROPHONE])
    var = cg.new_Pvariable(config[CONF_ID], mic_source)
    await cg.register_component(var, config)
    await microphone.register_microphone(var, config)

    cg.add(var.set_mode(config[CONF_MODE]))
