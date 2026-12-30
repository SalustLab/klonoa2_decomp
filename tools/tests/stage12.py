"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 25
PRIOR = "stage12/w24/a/manifest.json"
CORE = "c5ff964d42f03cff536a0200923c660e7db12ca6eb3fc57e9d109856d7693342"
CHECK = "6b9cd19b7182e3178f2f33880e1f17d1aa99ef460bd1520deef1f01a700009b0"
INDEX = "b08d8d42cf1c273145909ebe84b8f4b7cba4bb702be110d825a7c1fea463f260"
COMMON = "9edf757089c5c4bef7a8924accaf5bec4dfe2df3c3664701e2436df48faa45e5"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = set()
ADDITIONS = {
    "src/abe/ab_buppystone_a.cc", "src/abe/ab_elvil_d.cc", "src/abe/ab_hanabi_a.cc",
    "src/abe/ab_kaze_a.cc", "src/abe/ab_shibuki_b.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
