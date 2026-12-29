"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 1
PRIOR = "stage11/w12/a/manifest.json"
CORE = "5e86de2428501e3b4f8d2b460728093635aff0b94c5d32b937d03e08a8b10d7b"
CHECK = "64a7c8c9c7289ca703e8270c6d24379d468bc5f6c9f96253a52c0d7e35043dec"
INDEX = "85407fbfeba3256738fadf446aefdb894b8d6599c0743566b84a80d882de3683"
COMMON = "ef5c6915f961010683520517883048783299a592e1e6a33240c35a7cb07bd252"
CHANGED = {
    "src/abe/ab_aura_a.cc", "src/abe/ab_bubble_a.cc", "src/abe/ab_eb_mono_a.cc",
    "src/abe/ab_itemptcl_b.cc", "src/abe/ab_kazedama_c.cc", "src/abe/ab_object.cc",
    "src/abe/ab_sparc_a.cc", "src/abe/ab_util.cc", "src/nakano/gimmick/gimsys.c",
    "src/okanoyo/objsub.c", "src/okanoyo/okzfk00.c", "src/okanoyo/okzmain.c", "src/okanoyo/okzwk00.c",
    "src/okanoyo/okzwk08.c", "src/taka/taka_mem.cc", "src/taka/tk_moviesound.cc",
    "src/taka/tk_pp0105.cc", "src/taka/tk_smoke.cc", "src/taka/tk_tile.cc", "src/take/tornado.c",
    "src/vtusr/vtfiremain.c",
}
ADDITIONS = {
    "src/abe/ab_effecttable.cc", "src/abe/ab_reflection.cc", "src/hato/ht_boss01.c",
    "src/hato/ht_func.c", "src/hato/ht_gbl.c", "src/hato/ht_menu.c", "src/hato/ht_objfunc.c",
    "src/kazuya/func.c", "src/kazuya/objfunc.c", "src/nakano/gimmick/fobj00.c",
    "src/nakano/gimmick/gpdoor0.c", "src/nakano/gimmick/gpdoor1.c", "src/nakano/gimmick/s2bridge.c",
    "src/nakano/gimmick/st01gim.c", "src/nakano/gimmick/st04gim.c", "src/nakano/gimmick/st05gim.c",
    "src/nakano/klohit2.c", "src/okanoyo/object.c", "src/okanoyo/okdebug.c", "src/okanoyo/okfunc.c",
    "src/okanoyo/okzakoio.c", "src/okanoyo/okzsub.c", "src/okanoyo/overlaytest.c", "src/take/vshadow.c",
    "src/vtusr/ao/aoEnv.c", "src/vtusr/ao/aoParticle.c", "src/vtusr/taro/taromoviemain.c",
    "src/vtusr/vttmpprog.c", "src/vtusr/vtwavemain.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
