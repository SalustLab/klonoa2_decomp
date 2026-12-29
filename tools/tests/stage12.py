"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 23
PRIOR = "stage12/w22/a/manifest.json"
CORE = "4703588be32d7909cb0ed6fb91d58f0474997da9acc7297a114fc4f649670bd8"
CHECK = "23447d528cd2e58e4ea8fd7bdad288d86e6cd4dd40740f571d181c83e8e3279c"
INDEX = "f113808fc4cce49e0a1abd44ed48ff97e5265071cb3ea404024169c6835dafdb"
COMMON = "55faa9b99b2bdf63a2414019ad1305e47196b187a3bc46449e51fc22c5d8806d"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = set()
ADDITIONS = {
    "src/harada/hr_obcon2.c", "src/taka/taka_eff.cc", "src/taka/tk_line.cc",
    "src/taka/tk_startplate.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
