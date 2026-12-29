"""Replay a private Stage 11 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 7
PRIOR = "stage11/w6/a/manifest.json"
CORE = "2e03c42e1b9407d82406b48cc492c100d4294cda6dc202242a64901542029616"
CHECK = "f359746c2492225433a28df8e58e8029b77d95bdaabe549b009a071a7ad53c42"
INDEX = "577ab52d51f5a893fc4266e9b8f28ddd1c02af99dcd09ad7b3a3d17a33aa7def"
COMMON = "05e3300ae1edb83e4d04c8693c8749c25b65091cd52546ddaaff27f1d5937b67"
ADDITIONS = {
    "src/abe/ab_aura_a.cc", "src/abe/ab_bubble_a.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="11", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
