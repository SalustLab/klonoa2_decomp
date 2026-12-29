"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 15
PRIOR = "stage12/w14/a/manifest.json"
CORE = "120fc942f60820e63dcc68b08ba627c5ea58cb9865c182e5e00dd6e8656cbf81"
CHECK = "418732ff6691782297504145633be2989cd0a6a2331b1342cb18e843f74d4106"
INDEX = "28dc1ea3acc1b9fe6c655e26ee5c2fd716d981c2fbf740ac42eef4f8c2b15f8e"
COMMON = "40b7b88f305e1cde1442d24d5e9c113fb8d4574c9ba839fb99163f0933f81758"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = set()
ADDITIONS = {
    "src/abe/ab_elvil_a.cc", "src/abe/ab_shibuki_c.cc", "src/nakano/camera.c", "src/take/t_func.c",
    "src/take/t_menu.c", "src/take/view.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
