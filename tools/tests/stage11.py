"""Replay a private Stage 11 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 1
PRIOR = "stage10b/w10ok/a/manifest.json"
CORE = "827aef7ca40215b74ee80622d9bc8af67bd8e5ff4f74cddf5da98430cd92207b"
CHECK = "8f6d6478ba67ed6b345655ba6d1af20f8a22342e1d5819b824a88294ea780a97"
INDEX = "bfb580bb26b1065887790fe13a8576195e7fd318a31b3fd65a7a4903862299ab"
COMMON = "5b254b9789e014c1a8d38dc08e790555379d71f62a461d8f60efff0f69df3ee8"
ADDITIONS = {
    "src/hato/ht_b2sub.c", "src/hato/ht_b7bit.c", "src/hato/ht_bmyu.c", "src/hato/ht_boss03.c",
    "src/hato/ht_boss08.c", "src/hato/ht_jora.c", "src/hato/ht_tat.c", "src/hato/ht_zako.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="11", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
