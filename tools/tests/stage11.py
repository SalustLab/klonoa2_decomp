"""Replay a private Stage 11 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 10
PRIOR = "stage11/w9/a/manifest.json"
CORE = "385c8012d742266d702f97dd20820f5656a5e6c4e7c3a8338516598c73276c0c"
CHECK = "b702cb9bcf51e6eacc6036a43f53a322c49883ffda0b841faadc7e81db1f45ee"
INDEX = "77a4492ae6534aaad7aa3e4fbea7ad739dc2252be8b40349c0c5bbef5cc81dca"
COMMON = "af74c4be9bde93398ea75882e5f47de8aed1f135ab05fb2ca27255fd1eaebe78"
ADDITIONS = {
    "src/abe/ab_mfifo.cc", "src/harada/hr_anmdt.c", "src/hoshino/h_movie.cc", "src/nakano/mfunc.c",
    "src/nakano/nkfunc.c", "src/nakano/objfunc.c", "src/nakano/objnfunc.c", "src/nakano/readfile.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="11", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
