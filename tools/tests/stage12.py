"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 3
PRIOR = "stage12/w2/a/manifest.json"
CORE = "83ddea4e23b2e2295cf2b2e50739626bfd2030dec39e813a596795e519bd4c13"
CHECK = "9c6b25233d6f28496cf87278fd9a4ef740cdef1f0bda4732e6a4d9efd0cb6adf"
INDEX = "4963a8ca6caff8b0900cadeb8b6ed4f7961cd051bb0ec07aabfb85f734924b0e"
COMMON = "94c2e876060dba8b254a7cc6c293ba45ee6e7a9bb4134450b41cc29cac8916ad"
CHANGED = {
    "src/abe/ab_bubble_a.cc", "src/abe/ab_flaer.cc",
}
ADDITIONS = {
    "src/abe/ab_buppy_b.cc", "src/abe/ab_effect.cc", "src/abe/ab_elvil_a.cc", "src/abe/ab_jigen_a.cc",
    "src/abe/ab_pteff.cc", "src/abe/ab_tool.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
