"""Replay a private Stage 11 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 3
PRIOR = "stage11/w2/a/manifest.json"
CORE = "4323f628a0ea4d9c3b5936bd50a91552e200dd820f2e387558a744a2445d381c"
CHECK = "d783cb72b5a5ad445fb945c891de0297958cdfdb171dd793087dda6611c19e1e"
INDEX = "1d9d22917aafcc243929d27cae2e16891dfc61aa14d817a0414af7df87372c5a"
COMMON = "9a9d43c1cfeb01ef66e00db528756070e9ddd8ac98d8811276a4c25ffa04514a"
ADDITIONS = {
    "src/abe/ab_elvil_c.cc", "src/abe/ab_tsumuji_a.cc", "src/hato/ht_bg71.c", "src/taka/tk_accel.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="11", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
