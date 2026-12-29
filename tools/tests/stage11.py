"""Replay a private Stage 11 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 11
PRIOR = "stage11/w10/a/manifest.json"
CORE = "e31e973e5b604ad1a7d8b0293083410ce5aa9e9c078b9f8aed6d5b34d5be9363"
CHECK = "84fa5f4660b9aa8e57e4d255202efd94318f24679c15670a00592bf8da44fb0f"
INDEX = "ebe827cf131e8078bef88307493c324bd71f57fab907ef699a80b2e742aa3920"
COMMON = "292c6c5e8a1acc788f7283eed2210fc8bb144a8dcf8ea2b317a6351ce0e21283"
ADDITIONS = {
    "src/abe/ab_objtest.c", "src/harada/hr_pbgm.c", "src/harada/hr_pflag.c", "src/nakano/gmiss.c",
    "src/okanoyo/okinit.c", "src/take/berny.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="11", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
