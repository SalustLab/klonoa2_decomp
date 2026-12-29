"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 6
PRIOR = "stage12/w5/a/manifest.json"
CORE = "77cb9f9989f4b1231eac6f2afbd9263666888cb3b93a85d69c02f0dd668b6201"
CHECK = "75b7ceed2a72f2b9fb0d731c7f74903f097816b3f5f62d523f231adea5c7de21"
INDEX = "ee1225a7e7a2c2d213b7045d0b8a3242a3849b5c624433536748e26b0658f8d9"
COMMON = "3ba16d2fef815039428d21212092cb445a1a17f9e37cc470c71b2d64eb869986"
PHASE = "a89dd494edd01401680ff803977f758014eb111634babdc1438ca1ecb96e81b0"
CHANGED = {
    "src/taka/tk_pp0105.cc", "src/taka/tk_smoke.cc", "src/taka/tk_tile.cc", "src/taka/tk_tone.cc",
}
ADDITIONS = {
    "src/taka/tk_mirror.cc", "src/taka/tk_ssmk.cc", "src/taka/tk_startplate.cc", "src/taka/tk_warp.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
