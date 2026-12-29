"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 13
PRIOR = "stage12/w12/a/manifest.json"
CORE = "ced0d69b895a0f2e6f0cb1f084826af87252435efd8cfe845640cdef6116a040"
CHECK = "8ebd0a60c3aa5aff588cf8c5e497c80c327932039938267e8899a67a77997b2f"
INDEX = "e0de2cc57ac26aa548f061b15de938a6559ff426cf993effbb6d1b6c5cebf2d5"
COMMON = "69d7845c0a404eba5dce09ca99c3202f77d1b4555d1749f9da306fabf293890b"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = {
    "src/abe/ab_file.cc", "src/abe/ab_objfunc.cc", "src/abe/ab_sparc_a.cc",
}
ADDITIONS = {
    "src/abe/ab_kazedama.cc", "src/abe/ab_kazedama_c.cc", "src/abe/ab_shadow.cc",
    "src/abe/ab_shizuku_a.cc", "src/abe/ab_switch_events.cc", "src/kazuya/sample.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
