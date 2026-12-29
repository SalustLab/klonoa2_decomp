"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 8
PRIOR = "stage12/w7/a/manifest.json"
CORE = "351d6e600865866e3cf539850cd4ea8d2f13c6e2fdfedb406c3c1c7d2010aef9"
CHECK = "2ae313ff50ca59f0720f0f7c994e9bca7a847d0faeac2867bd658281094a65c7"
INDEX = "eaf6f3d62da4b2b9ab0aee40330f6f3c6e9c6c3940793596d3b9dd1281d5ecc0"
COMMON = "4a259c8b45eeb8f8d5108ce2a4027e619bb01e850c0e2ea70cbfb9ea5ebe50bb"
PHASE = "a89dd494edd01401680ff803977f758014eb111634babdc1438ca1ecb96e81b0"
CHANGED = {
    "src/kazuya/func.c", "src/okanoyo/okfunc.c", "src/vtusr/ao/aoParticle.c",
}
ADDITIONS = {
    "src/abe/ab_hanabicnt_a.cc", "src/harada/hr_obcon.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
