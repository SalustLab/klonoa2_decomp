"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 20
PRIOR = "stage12/w19/a/manifest.json"
CORE = "baed4f59900926fb660bf6ef9fe36e85ed91e000935d8207977522feb24d62c0"
CHECK = "a6161fdba82896cea0737fc5893706d486909944b8f874cb733571f06d807f51"
INDEX = "3ad89d48bfa68d39a5fb6f4cd4eca95eb6088687f466933d31ada50dca123e82"
COMMON = "53df0ac5f01478cf7358db1fca46f06d759b70062857af981b67355a44f15838"
PHASE = "977e5e3fe924395af93667dd6ff360b5035e09b1d633cedad80d044d988570a7"
CHANGED = {
    "src/abe/ab_shibuki_a.cc", "src/abe/ab_shibuki_c.cc", "src/abe/ab_shougrd_a.cc",
    "src/abe/ab_sonic_a.cc", "src/abe/ab_tsumuji_a.cc",
}
ADDITIONS = {
    "src/abe/ab_aura_c.cc", "src/abe/ab_bosshit_a.cc", "src/abe/ab_buppystone_a.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
