"""Replay a private Stage 11 link with the exact inputs from this checkpoint."""
import stage9a
import stage10a
import stage10b
from kl2lib.ownership import require

WAVE = 5
PRIOR = "stage11/w4/a/manifest.json"
CORE = "5df1a3cea02d4eb34f3b4e7a795ccba2f54539e9eadbcc4451798e6b03eea4b8"
CHECK = "fdc9c3ecbe272ad32db9f84f6e696d1cfe47730a2de5d4f8e1539a9665d7f25b"
INDEX = "574e90222b08140848295662fd3223f35b2075655848060fa788ba25b4e55459"
COMMON = "62aa31cf51fea0f6f20db9039de48f523004e1049cbf6b36959368bb055094bc"
ADDITIONS = {
    "src/abe/ab_shibuki_a.cc",
}


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return stage10b.checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE,
                                      additions=ADDITIONS)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="11", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
