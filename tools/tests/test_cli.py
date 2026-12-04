"""Command-line input is checked before anything is compiled or recorded."""

import pytest

import kl2


def test_a_source_must_stay_inside_src_even_through_dot_dot():
    assert kl2.source_arg("src/abe/ab_access.c") == "src/abe/ab_access.c"
    with pytest.raises(kl2.Fail):
        kl2.source_arg("src/../iop/entry.c")


def test_compare_lists_the_functions_whose_result_changed():
    def report(status, words=0, name="f"):
        return [{"source": "src/a.c", "functions": [{"symbol": name, "address": "0x00100000", "status": status,
                                                    "differing_words": words, "inline_asm": False}]},
                {"source": "src/b.c", "error": "does not compile"}]
    assert kl2.result_changes(report("DIFFER", 3), report("DIFFER", 3)) == []
    assert kl2.result_changes(report("EXACT"), report("ERROR")) == [
        ("src/a.c", "f", ("EXACT", "0x00100000", 0, False), ("ERROR", "0x00100000", 0, False))]
    # a renamed symbol is one function gone and one new
    assert [c[1] for c in kl2.result_changes(report("EXACT"), report("EXACT", name="g"))] == ["f", "g"]
