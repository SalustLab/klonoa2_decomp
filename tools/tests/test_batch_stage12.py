"""Changed providers must qualify again against the new checker index."""
from pathlib import Path

import pytest

import stage10b


def test_requalification_requires_exact_delta_and_same_path():
    rows = [dict(source="a.c", object="/a.o"), dict(source="b.c", object="/b.o")]
    core = {"a.c": ("/a.o", "first"), "b.c": ("/b.o", "second")}
    pins = {Path("/a.o"): "replacement", Path("/b.o"): "second"}

    def select(changed, reserved=()):
        return stage10b.select(rows, core, pins, set(), set(reserved), changed=changed)

    assert [r["optional"] for r in select({"a.c"})] == [True, False]
    for changed in (set(), {"b.c"}, {"a.c", "b.c"}, {"a.c", "c.c"}):
        with pytest.raises(ValueError):
            select(changed)
    with pytest.raises(ValueError):
        select({"a.c"}, {"a.c"})
    core["a.c"] = ("/other.o", "first")
    with pytest.raises(ValueError):
        select({"a.c"})
