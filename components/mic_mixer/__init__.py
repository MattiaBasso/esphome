"""Mixes the two channels of a stereo microphone into a mono microphone.

Exposed as a ``microphone`` platform; see ``microphone/__init__.py``.
"""

import esphome.codegen as cg

CODEOWNERS = ["@MattiaBasso"]

mic_mixer_ns = cg.esphome_ns.namespace("mic_mixer")
