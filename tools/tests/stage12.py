"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 14
PRIOR = "stage12/w13/a/manifest.json"
CORE = "72a08d60fe52de752e6d840cd5e0c7af5db4a399dcb0dd9d2fbaada561b2af3a"
CHECK = "e50fefa3f9ad61bbe060ab7e0575528c58bc119c1edf5ebdb5c126a3e521b1c2"
INDEX = "ef7b0f5b650496ae334be0e3b987eb0c99eee84df463f975779cd2ffb5ce3edc"
COMMON = "e59156dc282b26641545f69f7005056f92c4df3585b500b587a8ff43843a6e53"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = {
    "src/abe/ab_switch_events.cc",
}
ADDITIONS = {
    "src/abe/ab_effect.cc", "src/abe/ab_houshi_a.cc", "src/abe/ab_shibuki_c.cc", "src/harada/hr_main.c",
    "src/hato/ht_bcommon.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
