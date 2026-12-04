"""Demo-to-retail alignment pairs functions by name, code and order, and never crosses a pairing."""

import struct

from kl2lib.demo import align, masked


def words(*ws):
    return struct.pack(f"<{len(ws)}I", *ws)


def test_masking_clears_jump_targets_and_address_immediates_but_keeps_other_code():
    jal, lui, lw, addu = 0x0C04A1B2, 0x3C020040, 0x8C42A1F0, 0x00851021
    assert masked(words(jal, lui, lw, addu, 0, 0)) == words(0x0C000000, 0x3C020000, 0x8C420000, addu)


def test_names_in_both_builds_pair_only_in_address_order():
    retail = [("A", "a"), ("B", "b")]
    demo = [("B", "b"), ("A", "a")]
    pairs = align(retail, demo)
    assert len(pairs) == 1
    (r, (d, how)), = pairs.items()
    assert demo[d][0] == retail[r][0] and how == "name"


def test_an_unnamed_retail_function_pairs_by_code_inside_a_gap():
    retail = [("A", "a"), ("func_00100010", "same"), ("x", "x1"), ("C", "c")]
    demo = [("A", "a"), ("y", "y1"), ("helper", "same"), ("C", "c")]
    pairs = align(retail, demo)
    assert pairs[1] == (2, "gap-code")
    assert pairs[0] == (0, "name") and pairs[3] == (3, "name")
    assert 2 not in pairs  # x would cross helper, so it stays unpaired


def test_an_equal_sized_gap_without_other_evidence_pairs_in_order():
    retail = [("A", "a"), ("func_1", "p"), ("func_2", "q"), ("C", "c")]
    demo = [("A", "a"), ("s1", "r"), ("s2", "s"), ("C", "c")]
    assert align(retail, demo) == {0: (0, "name"), 1: (1, "order"), 2: (2, "order"), 3: (3, "name")}


def test_a_name_repeated_in_either_build_is_not_an_anchor():
    retail = [("freemem", "t"), ("A", "a"), ("freemem", "u")]
    demo = [("freemem", "t"), ("A", "a")]
    pairs = align(retail, demo)
    assert pairs[1] == (1, "name")
    assert pairs.get(0) == (0, "gap-name") and 2 not in pairs  # unique inside the gap, not overall
