"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 17
PRIOR = "stage12/w16/a/manifest.json"
CORE = "4265aac1fc58a59335bb48e11380c51f35650c8db638b10997cce29c8e2a2985"
CHECK = "952ee528ecbda3379d750b3d20d865da5ada40ac6264097f9ddb4747e457c5e6"
INDEX = "d7145f2496e33b4bb7795cacdb60e00f9cc26e6df7f93ab2e12cda64a1ddf0d0"
COMMON = "a2f66beba093c9f8e24d33343a12119128fdfcf61193afc1a69b9ef53b4f507d"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = set()
ADDITIONS = {
    "src/nakano/raycrs.c", "src/take/sfxcalc.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
