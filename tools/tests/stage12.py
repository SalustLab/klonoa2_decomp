"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 7
PRIOR = "stage12/w6/a/manifest.json"
CORE = "1b12949577d6a5d67a8f0403d8189ff47e1bc1c6c871f35a1618d474fcfe4f88"
CHECK = "1a5229a14c3f52038b1f1f6ad8a2d99a971a965383b19565d8566eeb2621c9a4"
INDEX = "3dc6ba058ce1d4faecd604863937c1016cf3d30520e1a36311b18cf990e9ee6f"
COMMON = "fee9af407bd7fb9435f31cb09270b007738c7c5856d3cf7ff7a27a40eb0318ec"
PHASE = "a89dd494edd01401680ff803977f758014eb111634babdc1438ca1ecb96e81b0"
CHANGED = set()
ADDITIONS = {
    "src/abe/ab_expcnt_a.cc", "src/abe/ab_hanabicnt_a.cc", "src/abe/ab_lensflaer.cc",
    "src/abe/ab_mfifo.cc", "src/harada/hr_mapv.c", "src/harada/hr_obcon2.c", "src/hato/ht_boss02.c",
    "src/kazuya/mcard_kl2.c", "src/nakano/gimmick/gim_test2.c", "src/nakano/gimmick/tatto.c",
    "src/okanoyo/okzwk02.c", "src/taka/taka_spr.cc", "src/taka/tk_radio.cc", "src/taka/tk_wave.cc",
    "src/taka/tk_wpole.cc", "src/taka/tk_wsmk.cc", "src/take/object.c", "src/vtusr/ao/vu1dump.c",
    "src/vtusr/kit/kitwavemain.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
