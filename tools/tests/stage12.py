"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 12
PRIOR = "stage12/w11/a/manifest.json"
CORE = "56d62cb127fb63bb2718629a5bc195bd397c57d2e0c00ae59b43c730c2c220a9"
CHECK = "06e3039a093317630b13cc899cbfa15a6246b05f402080dec8913f92abb2fd59"
INDEX = "66f9564d13b0839d0accd0f5b89a1ed06e7f8586d11f1688303727bddba06bb7"
COMMON = "a30d2d6ca2c6e5e33063ec6fc4583391639b45172b5f5ee3e70c286b1b64361d"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = set()
ADDITIONS = {
    "src/abe/ab_aura_c.cc", "src/abe/ab_bosshit_a.cc", "src/abe/ab_buppy_b.cc",
    "src/abe/ab_buppystone_a.cc", "src/abe/ab_hanabi_a.cc", "src/abe/ab_houshi_a.cc",
    "src/abe/ab_init.cc", "src/abe/ab_kaze_a.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
