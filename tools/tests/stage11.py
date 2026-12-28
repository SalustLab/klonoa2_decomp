"""Replay a private Stage 11 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 2
PRIOR = "stage11/w1final/a/manifest.json"
CORE = "2731dfb2d025589511b04cbd792a797adc13f3674ea7217fff6fb48c9e9e3eef"
CHECK = "950d18e323d73648d0e7d06757751b738c681ca1d3703fe2442a553a583aee20"
INDEX = "628209207802a7c3bf3063a6c623d2900df9dae97b070da780b73b48db4e53ec"
COMMON = "c009b7befc54176df1289fed407c3c3e1e840de26ac7a7f9d51e89b0919747e7"
ADDITIONS = {
    "src/abe/ab_file.cc", "src/hato/ht_boss00.c", "src/hato/ht_boss02.c", "src/hato/ht_boss04.c",
    "src/hato/ht_boss07.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="11", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
