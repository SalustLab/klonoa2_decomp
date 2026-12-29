"""Replay a private Stage 11 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 6
PRIOR = "stage11/w5/a/manifest.json"
CORE = "fe5d7b8abb64d9cbbdd290daa988d438ed5c4b319660e19d5c6c04c0dc44a370"
CHECK = "1d64caedb12fc2cdbcd846f2ef90bd788b1c10d800ff096e369b3cb72cfc5bd2"
INDEX = "85eb0473b0c8dffeedb92303a846a45f3147f679a3ac8782549a0caa06eb0832"
COMMON = "a8d2f3d6c25b43c95b061fe4189a8182c21c9716c6fce7e57ff7eabc2adfe137"
ADDITIONS = {
    "src/abe/ab_fire_b.cc", "src/abe/ab_rain_a.cc", "src/abe/ab_smoke.cc", "src/okanoyo/okzbios.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="11", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
