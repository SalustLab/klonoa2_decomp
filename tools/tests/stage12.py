"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 11
PRIOR = "stage12/w10/a/manifest.json"
CORE = "dad3359b4902fa13369061d37402776fbd4ef390b9bdd9fd04a039bf32658656"
CHECK = "07e804911f9eb9e1776a6cb93b909f557775942ae26750f515d256b2fa6e3c02"
INDEX = "0949870e31894e6c7acca6ad15369d38db4d2c9beb951a57db866aa7bf393b2e"
COMMON = "843e8aadcd576e978edfaace5a1a79d815a0308823b987e1ec8db4d34fb9b1a1"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = set()
ADDITIONS = {
    "src/abe/ab_effect.cc", "src/abe/ab_elvil_d.cc", "src/abe/ab_itemptcl_a.cc",
    "src/abe/ab_kazedama_b.cc", "src/abe/ab_kiryu_a.cc", "src/abe/ab_shibuki_c.cc",
    "src/abe/ab_tool.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
