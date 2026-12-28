"""Replay a private Stage 11 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 4
PRIOR = "stage11/w3/a/manifest.json"
CORE = "2e7f9a7fe6d1ffc6ce67c4839949c509ce0f520b6b1580c1cd7497b16f7e98d9"
CHECK = "1e29a3c5ac287b1132a2c86b39ec1e4a8353cb384c6d15de398c38d844ad2c95"
INDEX = "1b1f357bc93b2e87e3f60daa155979063ad720f959eae4da0a33078c6e166610"
COMMON = "5a8b85800e251e7cdf47227496906b4db5590e13a19883a49815f66633a008cb"
ADDITIONS = {
    "src/okanoyo/okggum00.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="11", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
