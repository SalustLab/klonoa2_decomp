"""Replay a private Stage 11 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 9
PRIOR = "stage11/w8/a/manifest.json"
CORE = "a84361ef83003ae545136a6ed81ce6a38366325d12a6fcd6a32e5b5bc794eba2"
CHECK = "af2fd6db335d84af3c7d758eb1a648b439405ae874adc798369258a686113ec1"
INDEX = "c00cb3ad7faa85b893aae2c99bd748d9a86d4b532e1a07821dc19d234c3f3c13"
COMMON = "2c783a63af59db318179ff4df2167f627291828fd70e810ec5427f9af59f53d6"
ADDITIONS = {
    "src/abe/ab_objfunc.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="11", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
