"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 16
PRIOR = "stage12/w15/a/manifest.json"
CORE = "c77dc758595d122d25e61647eea6a7b66efb1b8d354cc383c30b210b68c73b24"
CHECK = "e00cef24c71a6d0135329695b0a4a845e62b3022a91f9b8b5197838e7d030dd6"
INDEX = "61cd2ff95c22839eee50053d7430d24858031721552ab1d5f9b08821abcb0c66"
COMMON = "024295f05207d40b020f9cd0f7f2497ede07ff5f65d40231669606cf37739916"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = set()
ADDITIONS = {
    "src/abe/ab_bosshit_a.cc", "src/abe/ab_buppy_b.cc", "src/abe/ab_buppystone_a.cc",
    "src/abe/ab_houshi_a.cc", "src/abe/ab_itemptcl_a.cc", "src/abe/ab_kaze_a.cc",
    "src/abe/ab_ougu_a.cc", "src/abe/ab_pool_a.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
