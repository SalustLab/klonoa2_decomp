"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 10
PRIOR = "stage12/w9/a/manifest.json"
CORE = "bf2e368192a1777a29b85934a075e89de4285a542fff99a5420258189d95b229"
CHECK = "cd1b6f612bd77438851386a5271731bd4ee235a51b1b438fbbab0832027852f6"
INDEX = "99b48686f41f628fe5595da44c869008efa0b6d0ba9416c18d666bf896b8f484"
COMMON = "38eca1f7136b50bd56fae01fad83098277194c672c2a933da0efad4c077b4f39"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = {
    "src/abe/ab_lensflaer.cc", "src/abe/ab_shabon_a.cc",
}
ADDITIONS = {
    "src/abe/ab_elvil_d.cc", "src/abe/ab_exp01.cc", "src/abe/ab_hamon_a.cc", "src/abe/ab_hamon_b.cc",
    "src/abe/ab_hanabitama_a.cc", "src/abe/ab_kiryu_a.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
