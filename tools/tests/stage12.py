"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 19
PRIOR = "stage12/w18/a/manifest.json"
CORE = "dd2c6c6d2810b208641236e0c7ebb76e20934c7db4f3ad6a9ec09d1f9376d2c9"
CHECK = "29ae7f930b023aa873a81bd0d75a7fb6bfecc83e69f83237a59acb2877d4e81f"
INDEX = "a08336c05b31cebed7621eddb7ea799245040a084ab5749559ee1222969982b5"
COMMON = "817ef887a28ef3ff02ed682fbed9ebf99b23496efaf0eb3e3b832ce65bff61ff"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = {
    "src/abe/ab_aura_a.cc", "src/abe/ab_eb_mono_a.cc", "src/abe/ab_elvil_c.cc", "src/abe/ab_hahen_a.cc",
    "src/abe/ab_itemptcl_b.cc", "src/abe/ab_ptmodel.cc", "src/abe/ab_rain_a.cc",
}
ADDITIONS = {
    "src/take/motip.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
