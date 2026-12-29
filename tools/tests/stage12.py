"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 2
PRIOR = "stage12/w1/a/manifest.json"
CORE = "ec610567bf1f96a614a0f48c9817511c3f584845e0b69bca9463d0180b4c54f5"
CHECK = "9ef2bb3347f72805b46ce806fbd381c9fc749d1091e98af8689371643df91fce"
INDEX = "ebc86c2de628aa787a7b731e7940f337528c9ddfeef60378a98a274518018626"
COMMON = "0f0c7ce994418878a0773f5b873fa368eebec1a3e753f829295a07893261685d"
CHANGED = {
    "src/taka/tk_bezier.cc", "src/taka/tk_tkeffect.cc",
}
ADDITIONS = {
    "src/taka/tk_blur.cc", "src/taka/tk_flash.cc", "src/taka/tk_movegim.cc", "src/taka/tk_partman.cc",
    "src/taka/tk_pp1306.cc", "src/taka/tk_screen.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
