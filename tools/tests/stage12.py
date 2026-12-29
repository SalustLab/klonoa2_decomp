"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 22
PRIOR = "stage12/w21/a/manifest.json"
CORE = "9805d61792a62680dbc5c0b1f9b4f853f1a02afbfe0edfab006b4254cb699e30"
CHECK = "85b3deddf9a0b5e5223333ce6b53518c3b7e0a35b6caaddcd3c65c582882b4a1"
INDEX = "8be76b95d4b47c42e62cd6b14ee0bdf76fd2e9f36114a12f4b3b4714c23c7a42"
COMMON = "979a037237d4be35abc9f9377b0b825197382d3598093e3473e3582ec28936a4"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = set()
ADDITIONS = {
    "src/abe/ab_ougu_a.cc", "src/abe/ab_rikristone.cc", "src/abe/ab_shibuki_b.cc",
    "src/abe/ab_smoke_b.cc", "src/abe/ab_taki_b.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
