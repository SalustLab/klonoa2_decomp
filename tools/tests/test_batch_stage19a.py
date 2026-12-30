"""Retained GP loads of a private word in compiled small BSS."""
from dataclasses import replace
from types import SimpleNamespace

import pytest

from kl2lib import batch, batch_validate, binary
from test_batch import BASE, BSS
from test_ownership import words


def test_private_gp_load_needs_an_exact_slot_and_compiled_read_and_write():
    addr = binary.GP - 16
    part = batch.Piece(".sbss", addr, 4, "a.o", ".sbss")
    slot = batch.Symbol("slot", addr, 0, ".sbss", "a.o", "STT_NOTYPE", True)
    label = binary.Symbol("slot", addr, False, 4)
    rels = ((BASE+4, 7, ".sbss", addr), (BASE+8, 7, ".sbss", addr))
    unit = batch.Unit("a.cc", "a.o", "sha", ".text", BASE+4, 8, 0, 0, (slot,), (), rels, (part,))

    def check(load=0x8f83fff0, store=0xaf91fff0, owner=unit, names=(label,)):
        code = words(load, 0x8f82fff0, store)
        retail = binary.Retail([binary.Section(".text", BASE, len(code), code),
                                binary.Section(".sbss", addr-4, 12, None)], names)
        refs = {}
        batch.incoming(code, b"", [], [owner], refs, [], proof=SimpleNamespace(retail=retail, used={}))
        return refs

    assert check() == {BASE: ("base_sbss", 7, 4)}
    for change in [dict(load=0xaf83fff0), dict(load=0x8f83fff1), dict(load=0x8f80fff0),
                   dict(store=0xaf91fff4), dict(store=0x8f91fff0), dict(names=()),
                   dict(names=(label, binary.Symbol("alias", addr, False, 4))),
                   dict(owner=replace(unit, relocations=rels[:1])),
                   dict(owner=replace(unit, relocations=rels[1:])),
                   dict(owner=replace(unit, symbols=(slot, slot))),
                   dict(owner=replace(unit, data=(replace(part, size=3),)))]:
        with pytest.raises(ValueError, match="ambiguous data target"):
            check(**change)

    line = "lw $3, %gp_rel(base_sbss+0x4)($28)"
    layout = [BSS._replace(addr=addr-4, size=12)]
    assert batch.redirect_instruction(line, BASE, check()[BASE], {}, layout) == line
    with pytest.raises(ValueError, match="wrong GP"):
        batch.redirect_instruction(line.replace("0x4", "0x8"), BASE, check()[BASE], {}, layout)

    # The retained object must still have its section REL and exact addend.
    code = words(0x8f83fff0, 0x8f82fff0, 0xaf91fff0)
    retail = binary.Retail([binary.Section(".text", BASE, len(code), code),
                            binary.Section(".sbss", addr-4, 12, None)], [label])
    retained = batch.Piece(".text", BASE, 4, "retained.o", ".part")
    base = type("Base", (dict,), {"name": "base_sbss"})(st_shndx="SHN_UNDEF")

    def validate(owner=unit, raw=0x8f830004, ref=4):
        elf = SimpleNamespace(get_section_by_name=lambda _: SimpleNamespace(data=lambda: words(raw)))
        batch_validate._text(elf, [retained], code, {}, [part], {}, {BASE: (7, 1)},
                             {BASE: ("base_sbss", 7, ref)}, [None, base], SimpleNamespace(retail=retail), [owner])

    validate()
    for change in [dict(owner=replace(unit, relocations=())), dict(raw=0x8f830008), dict(ref=8)]:
        with pytest.raises(ValueError):
            validate(**change)
