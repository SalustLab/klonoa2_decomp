"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 5
PRIOR = "stage12/w4/a/manifest.json"
CORE = "bd8128c5df500df2c7c653e6b5476a7e48eb8850ba29d7c7a9608ad4f6f44526"
CHECK = "e0ecc5bd69738c57bb0159fa0f17cd739d959b57c9d351b26a7f90f7ddc612cb"
INDEX = "9e7e937d9641ea06496cfc7dd7e8f570b2ee0ad8cb8d330f0fa1ff710fc0c85b"
COMMON = "7ed0b263327dd6117b42187e2bfcb676be2438103b1b52decd8c553a68c7cee6"
PHASE = "a89dd494edd01401680ff803977f758014eb111634babdc1438ca1ecb96e81b0"
CHANGED = {
    "src/taka/tk_flame.cc", "src/taka/tk_loadplate.cc", "src/taka/tk_pp2601.cc",
}
ADDITIONS = {
    "src/taka/taka_eff.cc", "src/taka/tk_2de630.cc", "src/taka/tk_line.cc", "src/taka/tk_pp2700.cc",
    "src/taka/tk_radio.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
