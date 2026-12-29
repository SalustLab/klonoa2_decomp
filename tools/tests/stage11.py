"""Replay a private Stage 11 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 12
PRIOR = "stage11/w11/a/manifest.json"
CORE = "66bf60f782e8093e36644ce9a866bc080429b2c1a71f3f1c53c4fe67de1c2963"
CHECK = "fe11ae6b01455ec27db19d0022791174789ea6d09acde0ded0bc3db73e2559d9"
INDEX = "543bda2a4afcb30ecb5816ea9448c1ba690262824d408398196e21bca5d0b27a"
COMMON = "29535b3e50e34274a4da4cafb479b293f6c87a82fe1b02666105270e4fd22990"
ADDITIONS = {
    "src/harada/hr_obcon2.c", "src/harada/hrmenu.c", "src/nakano/game.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="11", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
