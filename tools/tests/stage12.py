"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 24
PRIOR = "stage12/w23/a/manifest.json"
CORE = "6facf9fa72a0ca5e753ab9e092708ee66974abe1f151e7983504b03dad32bed4"
CHECK = "a2a5b8de74bf18b306981b5dfe408f433a6a5ace66cd9290476706de97c21834"
INDEX = "f5bfb7b6987127dbf3bd2b5afd99089832bca8280acee7a345aec5241f3719bb"
COMMON = "265b122aa0f2ad673842953078554751f7e154db12ea6952078c87bdd5463ed8"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = set()
ADDITIONS = {
    "src/abe/ab_buppy_b.cc", "src/abe/ab_shizuku_a.cc", "src/abe/ab_vu0.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
