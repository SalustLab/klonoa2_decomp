"""Synthetic placement and relocation evidence for the experimental reader."""
import pytest

from kl2lib import batch
from test_batch import BASE, BSS, TEXT
from test_batch_data import fixture
from test_batch_stage10b_data import common
from test_ownership import RET, words


def test_explicit_bss_after_retained_prefix(tmp_path):
    with pytest.raises(ValueError, match="COMMON pool starts"):
        common(tmp_path, address=BSS.addr+8)
    unit = fixture(tmp_path, ".bss", 8, 3, 0x400008, bytes(8),
                   words(0x3c020000, 0x24420000, RET, 0), words(0x3c020040, 0x24420008, RET, 0),
                   (0, 0x505, 4, 0x506), symbols=[("cell", 0, 8, 17, 4)], align=8)
    layout = [TEXT, BSS._replace(name=".bss", flags=3)]
    _, pieces, definitions = batch.plan([unit], layout)
    assert unit.relocations == ((BASE, 5, "cell", 0x400008), (BASE+4, 6, "cell", 0x400008))
    assert unit.data == (batch.Piece(".bss", 0x400008, 8, unit.obj, ".bss"),)
    assert f'"{unit.obj}"(.bss)' in batch.script(layout, pieces, definitions)
    with pytest.raises(ValueError, match="overlapping"):
        batch.partition(layout, unit.data * 2)
