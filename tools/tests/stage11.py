"""Replay a private Stage 11 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 8
PRIOR = "stage11/w7/a/manifest.json"
CORE = "170ab53542028c690ffdcfb4188cb00740b0221c34877da11cb5019bdf8c41fb"
CHECK = "08bfdef6334ad42c524691ffc1ae59005ca768de49561c851846fa3bdf5d9f9a"
INDEX = "336413c282fcd7b31616feb63723e7212d4f5841d87475b912dc05a404c6e5c4"
COMMON = "c8fb6e6b9aa947329fd0b1706b9e7d2e7c25c02147084b5c06d220fe6a301db9"
ADDITIONS = {
    "src/abe/ab_eb_mono_a.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="11", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
