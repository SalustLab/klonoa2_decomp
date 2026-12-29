"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 18
PRIOR = "stage12/w17/a/manifest.json"
CORE = "111944ef748b9aeba7efa699d4f37e114ec9aa034e1dd8d1e7ce0a0ca62ca643"
CHECK = "6db549a3ff0b6a20c194a20311f2ae828f60edbbf9cb414df7ea7a8cd779f5c6"
INDEX = "8df5b40660b80be5c61be85f22d997df9213f57163103322f15ec66d00709eed"
COMMON = "36d881243ef162b3659c3f00ef3729f97ecde26d407e469925c010857256582c"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = {
    "src/abe/ab_hahen_a.cc", "src/abe/ab_smoke.cc", "src/abe/ab_sparc_a.cc", "src/okanoyo/okzbios.c",
}
ADDITIONS = {
    "src/abe/ab_aura_c.cc", "src/abe/ab_init.cc", "src/abe/ab_itemptcl_a.cc", "src/abe/ab_shizuku_a.cc",
    "src/abe/ab_switch_a.cc", "src/taka/taka_eff.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
