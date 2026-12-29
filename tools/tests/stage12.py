"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 21
PRIOR = "stage12/w20/a/manifest.json"
CORE = "cb72a1fcd13ebfb5efb8cd9f9385b4221dd2c2e5b4afb9ceee9c0196681ac0da"
CHECK = "6cc2aefaf4373603b42edae80da6434f269fce81b4aa475f145007d4f092e2fa"
INDEX = "a08c2cccf571e83cb8ad174db238b58b332baf1cdee446b4a413953477bcc6b5"
COMMON = "f8de53fbd2d01279119f79a2804e70b35fc7da6917b81d6da17c69e056764f87"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = set()
ADDITIONS = {
    "src/abe/ab_core_a.cc", "src/abe/ab_enemywave_a.cc", "src/abe/ab_exp00.cc",
    "src/abe/ab_hanabi_a.cc", "src/abe/ab_houshi_a.cc", "src/abe/ab_itemptcl_a.cc",
    "src/abe/ab_kaze_a.cc", "src/abe/ab_lightning_a.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
