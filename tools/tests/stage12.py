"""Replay a private Stage 12 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 9
PRIOR = "stage12/w8/a/manifest.json"
CORE = "411a4087ae85f706a87fe9e9cdadd38e4d1a0d2ebc6c3346e73ed9bfd5ed596f"
CHECK = "7780f12a425d7773b9206a9870bcb84a7e7fdbf5f87ca4e03cee97c59a778935"
INDEX = "85d3dbc264d3462f9d82db7c1e52c062d14e6a74f70cacdb46b5bc2d63a89bd1"
COMMON = "8b4d13610c9b3c8aff6c2b95775f6f317ecac3582ceb572a1481f14533d0c57f"
PHASE = "a89dd494edd01401680ff803977f758014eb111634babdc1438ca1ecb96e81b0"
CHANGED = set()
ADDITIONS = {
    "src/abe/ab_switch_events.cc", "src/abe/ab_tool.cc", "src/harada/hr_pcam.c", "src/okanoyo/okcam.c",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS, changed=CHANGED)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="12", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True, phase_pin=PHASE)
