"""Command-line input is checked before anything is compiled or recorded."""

import pytest

import kl2


def test_a_source_must_stay_inside_src_even_through_dot_dot():
    assert kl2.source_arg("src/abe/ab_access.c") == "src/abe/ab_access.c"
    with pytest.raises(kl2.Fail):
        kl2.source_arg("src/../iop/entry.c")
