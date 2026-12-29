"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 4
PRIOR = "stage12/w3/a/manifest.json"
CORE = "f731eaa509e503e394ea626158595eea4ce1a0fe6188e8216d3512e2c5dd4e9b"
CHECK = "f5486e78dd9f2c556375527f98e6fedff64d475f8c1a324e28047c7dd6fef6db"
INDEX = "20ffd7851ebeadd94c642520548eb07c95802bcd1aecb3626e4fcc7f1d1e7673"
COMMON = "c151e995da9167bab81b98f489faa9a1f25855a72f28296aae58e91d8d393f67"
PHASE = "a89dd494edd01401680ff803977f758014eb111634babdc1438ca1ecb96e81b0"
CHANGED = {
    "src/abe/ab_fire_b.cc",
}
ADDITIONS = {
    "src/abe/ab_jetimo_a.cc", "src/abe/ab_kazedama_b.cc", "src/abe/ab_laser_a.cc",
    "src/abe/ab_object.cc", "src/abe/ab_pool_a.cc", "src/abe/ab_taki_a.cc", "src/abe/ab_util.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
