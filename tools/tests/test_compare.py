"""The checker must never call a non-matching function EXACT.

Objects and retail images are built by hand from known MIPS encodings, so every case
states exactly what the original and the candidate contain.
"""

import struct

import pytest

from kl2lib.binary import Retail, Section, Symbol
from kl2lib.compare import (DIFFER, ERROR, EXACT, ObjectFile, ObjSection, ObjSymbol, Reloc, compare_function,
                            check_object, demangle, functions_with_inline_asm, link_problems)

TEXT = 0x00100000
JR_RA = 0x03E00008
NOP = 0x00000000
ADDU_V0_A0_A1 = 0x00851021  # addu $v0, $a0, $a1
ADDU_V0_A0_A2 = 0x00861021  # addu $v0, $a0, $a2


def words(*ws):
    return b"".join(struct.pack("<I", w) for w in ws)


def retail_with(code, *, extra_sections=(), symbols=()):
    sections = [Section(".text", TEXT, len(code), code), *extra_sections]
    return Retail(sections, [Symbol("f", TEXT, True), *symbols])


def object_with(code, *, relocs=(), sections=(), symbols=()):
    func = ObjSymbol("f", ".text", 0, len(code), "func", False)
    obj = ObjectFile({".text": ObjSection(".text", code, len(code), list(relocs)), **{s.name: s for s in sections}},
                     [func, *symbols])
    return obj, func


def check(obj_code, retail_code, *, relocs=(), sections=(), symbols=(), retail_sections=(), retail_symbols=()):
    obj, func = object_with(obj_code, relocs=relocs, sections=sections, symbols=symbols)
    retail = retail_with(retail_code, extra_sections=retail_sections, symbols=retail_symbols)
    return compare_function(obj, func, retail, TEXT)


def test_identical_code_is_exact():
    code = words(JR_RA, ADDU_V0_A0_A1)
    assert check(code, code).status == EXACT


def test_one_different_register_is_differ_at_that_word():
    res = check(words(JR_RA, ADDU_V0_A0_A2), words(JR_RA, ADDU_V0_A0_A1))
    assert res.status == DIFFER
    assert list(res.diffs) == [4]


def test_candidate_longer_than_retail_function_is_differ():
    # retail: f is 8 bytes, then the next function g starts
    retail = Retail([Section(".text", TEXT, 16, words(JR_RA, NOP, JR_RA, NOP))],
                    [Symbol("f", TEXT, True), Symbol("g", TEXT + 8, True)])
    obj, func = object_with(words(NOP, JR_RA, NOP))
    res = compare_function(obj, func, retail, TEXT)
    assert res.status == DIFFER
    assert "size" in " ".join(res.notes)
    assert sorted(res.diffs) == [0, 4, 8]  # the extra word at +8 counts as differing


def test_zero_alignment_padding_after_a_shorter_candidate_is_exact():
    res = check(words(JR_RA, ADDU_V0_A0_A1), words(JR_RA, ADDU_V0_A0_A1, NOP))
    assert res.status == EXACT


def test_eight_zero_bytes_after_a_shorter_candidate_are_not_padding():
    # functions are 8-byte aligned (measured: every retail tail after a ledger function is 0 or 4 bytes),
    # so two zero words are nops the candidate lacks
    res = check(words(JR_RA, ADDU_V0_A0_A1), words(JR_RA, ADDU_V0_A0_A1, NOP, NOP))
    assert res.status == DIFFER


def test_retail_code_after_a_shorter_candidate_is_differ():
    res = check(words(JR_RA, NOP), words(JR_RA, NOP, ADDU_V0_A0_A1, NOP))
    assert res.status == DIFFER
    # every retail word the candidate lacks counts, so an empty stub never ranks as "almost matching"
    assert sorted(res.diffs) == [8, 12]


def test_sixteen_zero_bytes_after_a_shorter_candidate_are_not_padding():
    # alignment padding is shorter than 16 bytes; a longer run of zeros is code the candidate lacks
    res = check(words(JR_RA, ADDU_V0_A0_A1), words(JR_RA, ADDU_V0_A0_A1, NOP, NOP, NOP, NOP))
    assert res.status == DIFFER


def test_function_absent_from_the_map_is_error():
    obj, func = object_with(words(JR_RA, NOP))
    res = compare_function(obj, func, retail_with(words(JR_RA, NOP, JR_RA, NOP)), TEXT + 8)
    assert res.status == ERROR


R_MIPS_32, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16 = 2, 4, 5, 6, 7
G_ADDR = 0x00123450


def jal(target):
    return 0x0C000000 | ((target >> 2) & 0x03FFFFFF)


def undefined(name):
    return ObjSymbol(name, None, 0, 0, "notype", False)


def call_g(retail_target, *, map_g=G_ADDR):
    g = undefined("g")
    return check(words(jal(0), NOP), words(jal(retail_target), NOP),
                 relocs=[Reloc(0, R_MIPS_26, g)], symbols=[g],
                 retail_symbols=[Symbol("g", map_g, True)] if map_g is not None else [])


def test_call_resolved_to_the_mapped_address_is_exact():
    assert call_g(G_ADDR).status == EXACT


def test_call_to_another_address_is_differ():
    assert call_g(G_ADDR + 0x40).status == DIFFER


def test_call_to_a_symbol_missing_from_the_map_is_error():
    assert call_g(G_ADDR, map_g=None).status == ERROR


def test_call_to_an_outside_name_the_map_gives_several_addresses_is_error():
    # the linker binds an outside reference to one definition; the map cannot tell which copy that is
    g = undefined("g")
    res = check(words(jal(0), NOP), words(jal(G_ADDR), NOP), relocs=[Reloc(0, R_MIPS_26, g)], symbols=[g],
                retail_symbols=[Symbol("g", G_ADDR, True), Symbol("g", G_ADDR + 0x40, True)])
    assert res.status == ERROR


def test_j_instead_of_jal_is_differ_even_with_the_right_target():
    g = undefined("g")
    res = check(words(jal(0), NOP), words(0x08000000 | (G_ADDR >> 2), NOP),
                relocs=[Reloc(0, R_MIPS_26, g)], symbols=[g], retail_symbols=[Symbol("g", G_ADDR, True)])
    assert res.status == DIFFER


def test_unknown_relocation_type_is_error():
    g = undefined("g")
    res = check(words(jal(0), NOP), words(jal(G_ADDR), NOP),
                relocs=[Reloc(0, 10, g)], symbols=[g], retail_symbols=[Symbol("g", G_ADDR, True)])
    assert res.status == ERROR


GAMEGBL = 0x0036F2F0


def lui_v0(imm):
    return 0x3C020000 | imm


def lw_v0_v0(imm):
    return 0x8C420000 | (imm & 0xFFFF)


def load_gamegbl_field(obj_offset, retail_offset, *, relocs=None, lw=lw_v0_v0):
    """lui $v0, %hi(GameGbl+off) / jr $ra / lw $v0, %lo(GameGbl+off)($v0), like abGetKlonoa."""
    g = undefined("GameGbl")
    value = GAMEGBL + retail_offset
    retail = words(lui_v0((value + 0x8000) >> 16), JR_RA, lw_v0_v0(value))
    obj = words(lui_v0(0), JR_RA, lw(obj_offset))
    if relocs is None:
        relocs = [Reloc(0, R_MIPS_HI16, g), Reloc(8, R_MIPS_LO16, g)]
    return check(obj, retail, relocs=relocs, symbols=[g], retail_symbols=[Symbol("GameGbl", GAMEGBL, False)])


def test_hi_lo_pair_with_addend_resolved_to_the_mapped_symbol_is_exact():
    assert load_gamegbl_field(0x38C, 0x38C).status == EXACT


def test_hi_lo_pair_with_the_wrong_field_offset_is_differ():
    assert load_gamegbl_field(0x388, 0x38C).status == DIFFER


def test_hi_without_lo_is_error():
    res = load_gamegbl_field(0x38C, 0x38C, relocs=[Reloc(0, R_MIPS_HI16, undefined("GameGbl"))])
    assert res.status == ERROR


def test_relocated_load_into_another_register_is_differ():
    lw_v1_v0 = lambda imm: 0x8C430000 | (imm & 0xFFFF)  # noqa: E731
    assert load_gamegbl_field(0x38C, 0x38C, lw=lw_v1_v0).status == DIFFER


@pytest.mark.parametrize("own_lo", [0x10, None])
def test_hi_whose_partner_is_in_another_function_needs_an_equal_lo_inside(own_lo):
    # a's %hi pairs with b's %lo (field 0). Inside a there is no %lo of GameGbl with that field: one with
    # another field (0x10), or none. Neither completes the %hi's address, so the word is unverifiable.
    g = undefined("GameGbl")
    a_code = words(lui_v0(0), lw_v0_v0(own_lo), JR_RA, NOP) if own_lo is not None else words(lui_v0(0), JR_RA, NOP, NOP)
    table = [Reloc(0, R_MIPS_HI16, g), Reloc(0x14, R_MIPS_LO16, g)]
    if own_lo is not None:
        table.append(Reloc(4, R_MIPS_LO16, g))
    a = ObjSymbol("a", ".text", 0, 0x10, "func", False)
    obj = ObjectFile({".text": ObjSection(".text", a_code + words(NOP, lw_v0_v0(0), JR_RA, NOP), 0x20, table)},
                     [a, ObjSymbol("b", ".text", 0x10, 0x10, "func", False), g])
    value = GAMEGBL + (own_lo or 0)
    retail_a = words(lui_v0((value + 0x8000) >> 16), lw_v0_v0(value), JR_RA, NOP) if own_lo is not None else \
        words(lui_v0((value + 0x8000) >> 16), JR_RA, NOP, NOP)
    retail = Retail([Section(".text", TEXT, 0x20, retail_a + bytes(0x10))],
                    [Symbol("a", TEXT, True), Symbol("b", TEXT + 0x10, True), Symbol("GameGbl", GAMEGBL, False)])
    assert compare_function(obj, a, retail, TEXT).status == ERROR


RODATA = 0x00400000
ONE_POINT_FIVE, TWO = struct.pack("<f", 1.5), struct.pack("<f", 2.0)


def lwc1_f0_v0(imm):
    return 0xC4400000 | (imm & 0xFFFF)


def load_literals(obj_rodata, retail_rodata, obj_offsets, retail_addresses):
    """lui $v0, %hi($LCn) / lwc1 $f0, %lo($LCn)($v0) for each literal, against the .rodata section symbol."""
    rodata_sym = ObjSymbol(".rodata", ".rodata", 0, 0, "section", True)
    obj_words, retail_words, relocs = [], [], []
    for off, addr in zip(obj_offsets, retail_addresses):
        relocs += [Reloc(len(obj_words) * 4, R_MIPS_HI16, rodata_sym), Reloc(len(obj_words) * 4 + 4, R_MIPS_LO16, rodata_sym)]
        obj_words += [lui_v0((off + 0x8000) >> 16), lwc1_f0_v0(off)]
        retail_words += [lui_v0((addr + 0x8000) >> 16), lwc1_f0_v0(addr)]
    return check(words(*obj_words, JR_RA, NOP), words(*retail_words, JR_RA, NOP),
                 relocs=relocs, symbols=[rodata_sym],
                 sections=[ObjSection(".rodata", obj_rodata, len(obj_rodata), [])],
                 retail_sections=[Section(".rodata", RODATA, len(retail_rodata), retail_rodata)])


def test_literal_with_the_same_bytes_in_retail_is_exact():
    retail_rodata = b"\0" * 0x10 + ONE_POINT_FIVE + b"\0" * 12
    assert load_literals(ONE_POINT_FIVE, retail_rodata, [0], [RODATA + 0x10]).status == EXACT


def test_literal_with_other_bytes_in_retail_is_differ():
    retail_rodata = b"\0" * 0x10 + TWO + b"\0" * 12
    assert load_literals(ONE_POINT_FIVE, retail_rodata, [0], [RODATA + 0x10]).status == DIFFER


def test_literals_laid_out_like_retail_are_exact():
    retail_rodata = b"\0" * 0x10 + ONE_POINT_FIVE + TWO + b"\0" * 8
    res = load_literals(ONE_POINT_FIVE + TWO, retail_rodata, [0, 4], [RODATA + 0x10, RODATA + 0x14])
    assert res.status == EXACT


def test_literals_placed_inconsistently_are_differ():
    # each literal's bytes exist in retail, but not at the same distance as in the object's .rodata
    retail_rodata = b"\0" * 0x10 + ONE_POINT_FIVE + b"\0" * 4 + TWO + b"\0" * 4
    res = load_literals(ONE_POINT_FIVE + TWO, retail_rodata, [0, 4], [RODATA + 0x10, RODATA + 0x18])
    assert res.status == DIFFER


GP = 0x003FE070
SBSS = 0x003FE000


def load_sbss_static(retail_address, retail_sections):
    """lw $v0, %gp_rel(.sbss+4)($gp): a zero-initialized static, gp-relative."""
    sbss = ObjSymbol(".sbss", ".sbss", 0, 0, "section", True)
    retail_lw = 0x8F820000 | ((retail_address - GP) & 0xFFFF)
    return check(words(0x8F820004, JR_RA, NOP), words(retail_lw, JR_RA, NOP),
                 relocs=[Reloc(0, R_MIPS_GPREL16, sbss)], symbols=[sbss],
                 sections=[ObjSection(".sbss", None, 8, [])], retail_sections=retail_sections)


def test_gp_relative_static_landing_in_retail_bss_is_exact():
    assert load_sbss_static(SBSS + 0xF4, [Section(".sbss", SBSS, 0x200, None)]).status == EXACT


def test_gp_relative_static_landing_in_initialized_retail_data_is_differ():
    assert load_sbss_static(SBSS + 0xF4, [Section(".sdata", SBSS, 0x200, b"\0" * 0x200)]).status == DIFFER


def test_gp_relative_local_reference_includes_the_objects_gp0():
    # In an object whose .reginfo gives gp0 = 0x4000 (83 of the baseline objects do), the field of a
    # %gp_rel against a local symbol holds offset - gp0. The function also reaches the same static through
    # %hi/%lo, which carries no gp0: read without gp0, the two references would place .sbss 0x4000 apart.
    sbss = ObjSymbol(".sbss", ".sbss", 0, 0, "section", True)
    obj, func = object_with(words(0x8F820000 | ((4 - 0x4000) & 0xFFFF), lui_v0(0), lw_v0_v0(4), JR_RA, NOP),
                            relocs=[Reloc(0, R_MIPS_GPREL16, sbss), Reloc(4, R_MIPS_HI16, sbss),
                                    Reloc(8, R_MIPS_LO16, sbss)],
                            symbols=[sbss], sections=[ObjSection(".sbss", None, 8, [])])
    obj.gp0 = 0x4000
    static = SBSS + 0xF4
    retail = retail_with(words(lw_v0_gp(static), lui_v0((static + 0x8000) >> 16), lw_v0_v0(static), JR_RA, NOP),
                         extra_sections=[Section(".sbss", SBSS, 0x200, None)])
    assert compare_function(obj, func, retail, TEXT).status == EXACT


def test_reference_through_the_symbol_of_a_section_the_object_does_not_load_is_error():
    # .reginfo and debug sections are not loaded: a reference to one cannot be placed in retail
    unloaded = ObjSymbol("", None, 0, 0, "section", True)
    stray = undefined("stray")
    res = check(words(jal(0), NOP), words(jal(G_ADDR), NOP), relocs=[Reloc(0, R_MIPS_26, unloaded)],
                symbols=[stray, unloaded], retail_symbols=[Symbol("stray", G_ADDR, True)])
    assert res.status == ERROR


R_MIPS_LITERAL = 8
LIT4 = 0x003F6080


def lwc1_f0_gp(imm):
    return 0xC7800000 | (imm & 0xFFFF)  # lwc1 $f0, imm($gp)


def test_each_use_of_a_literal_is_compared_where_retail_reads_it():
    # the candidate loads its one .lit4 entry (1.5f) twice; retail loads 1.5f, then 2.0f
    lit4 = ObjSymbol(".lit4", ".lit4", 0, 0, "section", True)
    retail_lit4 = ONE_POINT_FIVE + TWO
    res = check(words(lwc1_f0_gp(0), lwc1_f0_gp(0), JR_RA, NOP),
                words(lwc1_f0_gp(LIT4 - GP), lwc1_f0_gp(LIT4 + 4 - GP), JR_RA, NOP),
                relocs=[Reloc(0, R_MIPS_LITERAL, lit4), Reloc(4, R_MIPS_LITERAL, lit4)], symbols=[lit4],
                sections=[ObjSection(".lit4", ONE_POINT_FIVE, 4, [])],
                retail_sections=[Section(".lit4", LIT4, len(retail_lit4), retail_lit4)])
    assert (res.status, sorted(res.diffs)) == (DIFFER, [4])


def lw_v0_gp(address):
    return 0x8F820000 | ((address - GP) & 0xFFFF)  # lw $v0, %gp_rel(address)($gp)


def file_reading(variables, reads, *, section=".sbss", data=None, retail_section=None, retail_data=None,
                 map_symbols=()):
    """check_object on a file whose functions f0, f1, ... each load one 4-byte static of `section`.

    variables: static names, at offsets 0, 4, ... (None: no symbol starts there, the word belongs to the
    variable before it); reads: (word index, address retail loads) per function. Retail's data section
    (named like `section` unless retail_section says otherwise) starts at SBSS.
    """
    sec_sym = ObjSymbol(section, section, 0, 0, "section", True)
    symbols = [sec_sym] + [ObjSymbol(name, section, 4 * i, 4, "object", True)
                           for i, name in enumerate(variables) if name]
    code, relocs, retail_code, retail_symbols = b"", [], b"", list(map_symbols)
    for k, (var, address) in enumerate(reads):
        symbols.append(ObjSymbol(f"f{k}", ".text", 0x10 * k, 12, "func", False))
        relocs.append(Reloc(0x10 * k, R_MIPS_GPREL16, sec_sym))
        code += words(0x8F820000 | (4 * var), JR_RA, NOP, 0)
        retail_code += words(lw_v0_gp(address), JR_RA, NOP, 0)
        retail_symbols.append(Symbol(f"f{k}", TEXT + 0x10 * k, True))
    obj = ObjectFile({".text": ObjSection(".text", code, len(code), relocs),
                      section: ObjSection(section, data, 4 * len(variables), [])}, symbols)
    retail = Retail([Section(".text", TEXT, len(retail_code), retail_code),
                     Section(retail_section or section, SBSS, 0x200, retail_data)], retail_symbols)
    return [r.status for r in check_object(obj, retail)]


def test_functions_of_one_file_that_place_its_statics_differently_are_differ():
    # each function alone is consistent; together they put .sbss at two different addresses
    assert file_reading(["a", "b"], [(0, SBSS + 0x10), (1, SBSS + 0x40)]) == [DIFFER, DIFFER]


def test_functions_of_one_file_that_agree_on_where_its_statics_are_are_exact():
    assert file_reading(["a", "b"], [(0, SBSS + 0x10), (1, SBSS + 0x14)],
                        map_symbols=[Symbol("b", SBSS + 0x14, False)]) == [EXACT, EXACT]


def test_statics_that_only_agree_on_their_distances_need_the_map_to_confirm_their_place():
    # retail may really read two globals of another file there (audit case A2): distances prove the
    # code, not that this file's statics sit there
    assert file_reading(["a", "b"], [(0, SBSS + 0x10), (1, SBSS + 0x14)]) == [ERROR, ERROR]
    # nor does the map naming another symbol there
    assert file_reading(["a", "b"], [(0, SBSS + 0x10), (1, SBSS + 0x14)],
                        map_symbols=[Symbol("gFoo", SBSS + 0x10, False)]) == [ERROR, ERROR]


def test_a_map_symbol_that_covers_exactly_the_files_section_confirms_its_place():
    # hr_pread.c: the map's HR_PREAD (size 0x3C) starts where the file's .sbss (0x3C bytes) lands
    covering = file_reading(["a", "b"], [(0, SBSS + 0x10), (1, SBSS + 0x14)],
                            map_symbols=[Symbol("HR_A", SBSS + 0x10, False, 8)])
    other_size = file_reading(["a", "b"], [(0, SBSS + 0x10), (1, SBSS + 0x14)],
                              map_symbols=[Symbol("gFoo", SBSS + 0x10, False, 4)])
    assert (covering, other_size) == ([EXACT, EXACT], [ERROR, ERROR])
    # for a single item it is that item under another name (hMovInit's mD, which the map calls mV)
    assert file_reading(["a"], [(0, SBSS + 0x10)], map_symbols=[Symbol("mV", SBSS + 0x10, False, 4)]) == [ERROR]


def test_the_only_zero_initialized_static_of_a_file_needs_the_map_to_name_it_there():
    # nothing else fixes where .sbss lands: any zero-initialized word in retail would do
    assert file_reading(["a"], [(0, SBSS + 0x10)]) == [ERROR]
    assert file_reading(["a"], [(0, SBSS + 0x10)], map_symbols=[Symbol("a", SBSS + 0x10, False)]) == [EXACT]


def test_a_file_whose_zero_initialized_static_lands_in_initialized_retail_data_is_differ():
    assert file_reading(["a"], [(0, SBSS + 0x10)], retail_section=".sdata", retail_data=bytes(0x200)) == [DIFFER]


def test_the_only_initialized_static_of_a_file_is_confirmed_by_bytes_other_than_zeros():
    retail_sdata = bytes(0x10) + struct.pack("<I", 7) + bytes(0x200 - 0x14)
    seven = file_reading(["a"], [(0, SBSS + 0x10)], section=".sdata", data=struct.pack("<I", 7),
                         retail_data=retail_sdata)
    zero = file_reading(["a"], [(0, SBSS + 0x20)], section=".sdata", data=bytes(4), retail_data=retail_sdata)
    assert (seven, zero) == ([EXACT], [ERROR])


def global_then_anonymous_item(item_address):
    """lw `flag` (a global defined at .sdata+0; the map: SBSS+0x80), then lw the anonymous item at .sdata+8."""
    sdata_sym = ObjSymbol(".sdata", ".sdata", 0, 0, "section", True)
    flag = ObjSymbol("flag", ".sdata", 0, 8, "object", False)
    item = b"ABCDEFG\0"
    retail_sdata = bytearray(0x200)
    retail_sdata[item_address - SBSS:item_address - SBSS + 8] = item
    return check(words(0x8F820000, 0x8F820008, JR_RA, NOP),
                 words(lw_v0_gp(SBSS + 0x80), lw_v0_gp(item_address), JR_RA, NOP),
                 relocs=[Reloc(0, R_MIPS_GPREL16, sdata_sym), Reloc(4, R_MIPS_GPREL16, sdata_sym)],
                 symbols=[sdata_sym, flag], sections=[ObjSection(".sdata", bytes(8) + item, 16, [])],
                 retail_sections=[Section(".sdata", SBSS, 0x200, bytes(retail_sdata))],
                 retail_symbols=[Symbol("flag", SBSS + 0x80, False)])


def test_a_global_the_map_places_also_places_the_rest_of_its_section():
    # okprofile.c: the map puts profileflag (.sdata+0) at one place, the strings after it imply another
    assert global_then_anonymous_item(SBSS + 0x88).status == EXACT
    assert global_then_anonymous_item(SBSS + 0x40).status == DIFFER


def test_bytes_retail_does_not_hold_confirm_nothing():
    # static struct {int a, b;} s = {0, 5}: f0 reads s.a, f1 reads s.b, but retail holds 7 where s.b would be
    retail_sdata = bytearray(0x200)
    retail_sdata[0x14:0x18] = struct.pack("<I", 7)
    assert file_reading(["s", None], [(0, SBSS + 0x10), (1, SBSS + 0x14)], section=".sdata",
                        data=struct.pack("<II", 0, 5), retail_data=bytes(retail_sdata)) == [ERROR, DIFFER]


def test_a_files_literal_pool_sits_at_one_place_like_its_other_data():
    # the linker does not merge .lit4: retail holds each file's pool as one block
    retail_lit4 = bytearray(0x200)
    retail_lit4[0x10:0x14], retail_lit4[0x40:0x44] = ONE_POINT_FIVE, TWO
    assert file_reading(["a", "b"], [(0, SBSS + 0x10), (1, SBSS + 0x40)], section=".lit4",
                        data=ONE_POINT_FIVE + TWO, retail_data=bytes(retail_lit4)) == [DIFFER, DIFFER]


def test_data_must_land_in_the_retail_section_its_own_section_becomes():
    # static float k = 1.5f is in .sdata; retail reads the same value from .lit4, where .sdata cannot go
    sdata_sym = ObjSymbol(".sdata", ".sdata", 0, 0, "section", True)
    k = ObjSymbol("k", ".sdata", 0, 4, "object", True)

    def reading_from(retail_section):
        return check(words(lwc1_f0_gp(0), JR_RA, NOP), words(lwc1_f0_gp(LIT4 - GP), JR_RA, NOP),
                     relocs=[Reloc(0, R_MIPS_GPREL16, sdata_sym)], symbols=[sdata_sym, k],
                     sections=[ObjSection(".sdata", ONE_POINT_FIVE, 4, [])],
                     retail_sections=[Section(retail_section, LIT4, 4, ONE_POINT_FIVE)]).status

    assert (reading_from(".sdata"), reading_from(".lit4")) == (EXACT, DIFFER)


def load_global(data, retail_section):
    """lw $v0, %gp_rel(gFlag)($gp): gFlag is defined here, and the map places it at SBSS+0x80, where retail has 7."""
    sdata_sym = ObjSymbol(".sdata", ".sdata", 0, 0, "section", True)
    flag = ObjSymbol("gFlag", ".sdata", 0, 4, "object", False)
    retail_data = bytearray(0x200)
    retail_data[0x80:0x84] = struct.pack("<I", 7)
    return check(words(0x8F820000, JR_RA, NOP), words(lw_v0_gp(SBSS + 0x80), JR_RA, NOP),
                 relocs=[Reloc(0, R_MIPS_GPREL16, sdata_sym)], symbols=[sdata_sym, flag],
                 sections=[ObjSection(".sdata", data, 4, [])],
                 retail_sections=[Section(retail_section, SBSS, 0x200, bytes(retail_data))],
                 retail_symbols=[Symbol("gFlag", SBSS + 0x80, False)]).status


def test_a_global_the_map_places_is_checked_like_the_files_other_data():
    seven, other = struct.pack("<I", 7), struct.pack("<I", 0x1234)
    assert (load_global(seven, ".sdata"), load_global(other, ".sdata"), load_global(seven, ".data")) == \
        (EXACT, DIFFER, DIFFER)


def switch_function(retail_table):
    """A jump table in .rodata whose entries point at two labels inside the function."""
    text_sym = ObjSymbol(".text", ".text", 0, 0, "section", True)
    rodata_sym = ObjSymbol(".rodata", ".rodata", 0, 0, "section", True)
    table = RODATA + 0x20
    obj_code = words(lui_v0(0), lw_v0_v0(0), 0x00400008, NOP, JR_RA, NOP, JR_RA, NOP)  # jr $v0
    retail_code = words(lui_v0((table + 0x8000) >> 16), lw_v0_v0(table), 0x00400008, NOP, JR_RA, NOP, JR_RA, NOP)
    retail_rodata = b"\0" * 0x20 + words(*retail_table)
    obj_rodata = words(0x10, 0x18)
    return check(obj_code, retail_code,
                 relocs=[Reloc(0, R_MIPS_HI16, rodata_sym), Reloc(4, R_MIPS_LO16, rodata_sym)],
                 symbols=[text_sym, rodata_sym],
                 sections=[ObjSection(".rodata", obj_rodata, 8,
                                      [Reloc(0, R_MIPS_32, text_sym), Reloc(4, R_MIPS_32, text_sym)])],
                 retail_sections=[Section(".rodata", RODATA, len(retail_rodata), retail_rodata)])


def test_jump_table_pointing_at_the_same_labels_is_exact():
    assert switch_function([TEXT + 0x10, TEXT + 0x18]).status == EXACT


def test_jump_table_with_swapped_cases_is_differ():
    assert switch_function([TEXT + 0x18, TEXT + 0x10]).status == DIFFER


# Names emitted by ee-gcc 2.9-991111-01 for these constructs (probe compiled 2026-12-03),
# spelled the way tools/symbol_addrs.txt spells them.
@pytest.mark.parametrize("mangled, mapped", [
    ("rand__6randMT", "randMT::rand"),
    ("GetNormalDistribution__6randMTff", "randMT::GetNormalDistribution"),
    ("__6randMTUi", "randMT::ctor"),
    ("_$_6randMT", "randMT::dtor"),
    ("srandMT__FUi", "srandMT"),
    ("noargs__Fv", "noargs"),
    ("Init__Q214CParticlePoolA8CMonitor", "CParticlePoolA::CMonitor::Init"),
    ("Update__t14CObjectManager1Z10CObjSmokeB", "CObjectManager<CObjSmokeB>::Update"),
    ("deallocate__Q23ntlt9allocator1Z9CParticleP9CParticle", "ntl::allocator<CParticle>::deallocate"),
    ("Next__t8CObjwork1ZQ214CParticlePoolA8CMonitor", "CObjwork<CParticlePoolA::CMonitor>::Next"),
    ("Delete__H1Z10CObjSmokeB_4HeapPX01_v", "Heap::Delete<CObjSmokeB>"),
    ("cfunc", None),
    ("abGetKlonoa", None),
])
def test_gcc2_names_translate_to_the_symbol_map_spelling(mangled, mapped):
    assert demangle(mangled) == mapped


def test_call_to_a_mangled_method_resolves_through_the_map_spelling():
    m = undefined("generateMT__6randMT")
    res = check(words(jal(0), NOP), words(jal(G_ADDR), NOP), relocs=[Reloc(0, R_MIPS_26, m)], symbols=[m],
                retail_symbols=[Symbol("randMT::generateMT", G_ADDR, True)])
    assert res.status == EXACT


def two_function_object():
    """Two 8-byte functions: `known` (a unique name) followed by `Init` (a name several TUs use)."""
    code = words(JR_RA, NOP, JR_RA, ADDU_V0_A0_A1)
    known = ObjSymbol("known", ".text", 0, 8, "func", False)
    init = ObjSymbol("Init", ".text", 8, 8, "func", True)
    return ObjectFile({".text": ObjSection(".text", code, 16, [])}, [known, init])


def retail_with_two_inits():
    # Init at TEXT+0x08 (right after `known`, same TU) and an unrelated Init at TEXT+0x18
    code = words(JR_RA, NOP, JR_RA, ADDU_V0_A0_A1, JR_RA, NOP, JR_RA, ADDU_V0_A0_A2)
    return Retail([Section(".text", TEXT, len(code), code)],
                  [Symbol("known", TEXT, True), Symbol("Init", TEXT + 8, True),
                   Symbol("other", TEXT + 0x10, True), Symbol("Init", TEXT + 0x18, True)])


def test_shared_name_resolves_to_the_copy_inside_this_translation_unit():
    results = {r.symbol: r for r in check_object(two_function_object(), retail_with_two_inits())}
    assert (results["Init"].status, results["Init"].address) == (EXACT, TEXT + 8)


def test_shared_name_without_a_unique_neighbour_is_error():
    obj = two_function_object()
    obj.symbols[0].name = "unknown"
    results = {r.symbol: r for r in check_object(obj, retail_with_two_inits())}
    assert results["Init"].status == ERROR
    assert results["unknown"].status == ERROR


def static_pair_object(main_code=ADDU_V0_A0_A1):
    """Two static 8-byte functions, `Init` then `Main`, and nothing with a unique name."""
    code = words(JR_RA, NOP, JR_RA, main_code)
    return ObjectFile({".text": ObjSection(".text", code, 16, [])},
                      [ObjSymbol("Init", ".text", 0, 8, "func", True), ObjSymbol("Main", ".text", 8, 8, "func", True)])


def retail_with_two_static_pairs(second_init_words=2):
    # Two files define static Init and Main: one at TEXT, with Main 8 bytes after Init, and one at TEXT+0x10
    second_init = [JR_RA] + [NOP] * (second_init_words - 1)
    code = words(JR_RA, NOP, JR_RA, ADDU_V0_A0_A1, *second_init, JR_RA, ADDU_V0_A0_A2)
    second = TEXT + 0x10
    return Retail([Section(".text", TEXT, len(code), code)],
                  [Symbol("Init", TEXT, True), Symbol("Main", TEXT + 8, True),
                   Symbol("Init", second, True), Symbol("Main", second + 4 * second_init_words, True)])


def test_static_names_resolve_to_the_copies_that_keep_this_files_layout():
    results = {r.symbol: r for r in check_object(static_pair_object(), retail_with_two_static_pairs(4))}
    assert [(results[n].status, results[n].address) for n in ("Init", "Main")] == [(EXACT, TEXT), (EXACT, TEXT + 8)]


def test_static_names_two_files_lay_out_alike_stay_ambiguous():
    results = check_object(static_pair_object(), retail_with_two_static_pairs(2))
    assert [(r.status, r.address) for r in results] == [(ERROR, None), (ERROR, None)]


def test_static_names_follow_the_layout_even_when_the_other_copy_has_this_code():
    # Main's bytes are the second file's Main; the layout still says this file is the first one
    results = check_object(static_pair_object(main_code=ADDU_V0_A0_A2), retail_with_two_static_pairs(4))
    assert [(r.status, r.address) for r in results] == [(EXACT, TEXT), (DIFFER, TEXT + 8)]


def test_pinned_address_overrides_the_name():
    results = {r.symbol: r for r in check_object(two_function_object(), retail_with_two_inits(),
                                                 pins={"Init": TEXT + 0x18})}
    assert (results["Init"].status, results["Init"].address) == (DIFFER, TEXT + 0x18)


def test_two_functions_of_one_file_resolving_to_one_address_are_error():
    # two overloads of C::f demangle to the map's one C::f; one retail function cannot be both
    code = words(JR_RA, NOP, JR_RA, NOP)
    obj = ObjectFile({".text": ObjSection(".text", code, 16, [])},
                     [ObjSymbol("f__1Ci", ".text", 0, 8, "func", False), ObjSymbol("f__1Cf", ".text", 8, 8, "func", False)])
    retail = Retail([Section(".text", TEXT, 16, code)], [Symbol("C::f", TEXT, True), Symbol("g", TEXT + 8, True)])
    assert [r.status for r in check_object(obj, retail)] == [ERROR, ERROR]


def test_link_problems_finds_what_only_a_link_would_reject():
    def obj(*symbols):
        return ObjectFile({}, list(symbols))
    objects = {
        "src/a.c": obj(ObjSymbol("twice", ".text", 0, 8, "func", False), ObjSymbol("helper", ".text", 8, 8, "func", True),
                       ObjSymbol("ok", ".text", 16, 8, "func", False)),
        "src/b.c": obj(ObjSymbol("twice", ".text", 0, 8, "func", False), undefined("helper"), undefined("ok"),
                       undefined("libc_function")),
        "src/c.cc": obj(undefined("sceDmaSync__FP10sceDmaChanii"), undefined("Method__1C")),
        "src/d.cc": obj(ObjSymbol("Method__1C", ".text", 0, 8, "func", False)),
    }
    problems = link_problems(objects)
    assert len(problems) == 3
    assert any("twice" in p and "src/a.c" in p and "src/b.c" in p for p in problems)
    assert any("helper" in p and "static" in p for p in problems)
    assert any("sceDmaSync__FP10sceDmaChanii" in p for p in problems)


def test_call_to_a_function_of_the_same_file_must_reach_the_copy_this_file_resolved():
    # `Init` is defined here and sits right before `user`; the map also names another Init elsewhere
    text_sym = ObjSymbol(".text", ".text", 0, 0, "section", True)
    init = ObjSymbol("Init", ".text", 0, 8, "func", True)
    user = ObjSymbol("user", ".text", 8, 8, "func", False)
    obj = ObjectFile({".text": ObjSection(".text", words(JR_RA, NOP, jal(0), NOP), 16,
                                          [Reloc(8, R_MIPS_26, text_sym)])}, [text_sym, init, user])

    def user_calling(target):
        code = words(JR_RA, NOP, jal(target), NOP, JR_RA, NOP)
        retail = Retail([Section(".text", TEXT, len(code), code)],
                        [Symbol("Init", TEXT, True), Symbol("user", TEXT + 8, True), Symbol("Init", TEXT + 0x10, True)])
        return {r.symbol: r.status for r in check_object(obj, retail)}["user"]

    assert (user_calling(TEXT), user_calling(TEXT + 0x10)) == (EXACT, DIFFER)


# Compiler output (ee-gcc 2.9, -O1) for a C file with one inline-asm statement.
COMPILED_ASM = """
\t.ent\tplain
plain:
\tj\t$31
\t.end\tplain
\t.ent\twithasm
withasm:
 #APP
\tsync.l
 #NO_APP
\tj\t$31
\t.end\twithasm
 #APP
\t.globl handwritten
\t.ent handwritten
handwritten:
\tjr $31
\t.end handwritten
 #NO_APP
"""


def functions(*names):
    return ObjectFile({}, [ObjSymbol(name, ".text", 0, 8, "func", False) for name in names])


def test_functions_with_inline_asm_are_flagged():
    flagged = functions_with_inline_asm(COMPILED_ASM, functions("plain", "withasm", "handwritten"))
    assert flagged == {"withasm", "handwritten"}


# INCLUDE_ASM style: the function comes from an assembly file the compiler never sees.
INCLUDED_ASM = """
 #APP
\t.include "asm/nonmatchings/f.s"
 #NO_APP
\t.ent\tplain
plain:
\tj\t$31
\t.end\tplain
"""


def test_functions_that_included_assembly_defines_are_flagged():
    assert functions_with_inline_asm(INCLUDED_ASM, functions("plain", "f")) == {"f"}


SDK_HEADER = "/build/include/sdk/hw.h"
PREPROCESSED = f'''# 1 "/build/src/test.c"
# 1 "{SDK_HEADER}" 1
static inline void fence(void) {{
    __asm__ volatile("sync.l");
}}
# 1 "/build/src/test.c" 2
void f(void) {{ fence(); }}
'''


def helper_asm(instruction):
    return f"""
    .ent f
    f:
    .stabs "{SDK_HEADER}",132,0,0,$Ltext1
    $LM3:
    .stabn 68,0,2,$LM3
    #APP
    {instruction}
    #NO_APP
    .end f
    """


@pytest.fixture
def flagged(tmp_path):
    header = tmp_path / "include/sdk/hw.h"
    header.parent.mkdir(parents=True)
    header.write_text('static inline void fence(void) {\n    __asm__ volatile("sync.l");\n}\n')

    def check(asm, preprocessed=PREPROCESSED, source='#include <hw.h>\nvoid f(void) { fence(); }'):
        return functions_with_inline_asm(asm.replace("/build/", f"{tmp_path}/"), functions("f"), root=tmp_path,
                                         preprocessed=preprocessed.replace("/build/", f"{tmp_path}/"), source=source)
    return check


@pytest.mark.parametrize("contents", [
    None, "", "int x;\nint y;\n", '__asm__("sync.l");\n', '\n/* __asm__ */', '\nconst char *s = "asm";',
])
def test_header_line_must_exist_on_disk(tmp_path, flagged, contents):
    header = tmp_path / "include/sdk/hw.h"
    if contents is None:
        header.unlink()
    else:
        header.write_text(contents)
    assert flagged(helper_asm("sync.l")) == {"f"}


def test_header_cannot_resolve_outside_build_root(tmp_path):
    root = tmp_path / "build"
    header = root / "include/sdk/hw.h"
    header.parent.mkdir(parents=True)
    outside = tmp_path / "external.h"
    outside.write_text('\n__asm__("sync.l");\n')
    header.symlink_to(outside)
    asm = helper_asm("sync.l").replace("/build/", f"{root}/")
    pre = PREPROCESSED.replace("/build/", f"{root}/")
    assert functions_with_inline_asm(asm, functions("f"), root=root, preprocessed=pre,
                                     source="#include <hw.h>") == {"f"}


def test_local_header_cannot_claim_an_existing_sdk_asm_line(tmp_path, flagged):
    local = tmp_path / "src/local.h"
    local.parent.mkdir()
    local.write_text(f'# 2 "{tmp_path}/include/sdk/hw.h" 1\n__asm__("sync.l");\n# 4 "{local}" 2\n')
    pre = PREPROCESSED.replace(f'# 1 "{SDK_HEADER}" 1', f'# 1 "/build/src/local.h" 1\n# 1 "{SDK_HEADER}" 1')
    pre = pre.replace('# 1 "/build/src/test.c" 2', '# 3 "/build/src/local.h" 2\n# 1 "/build/src/test.c" 2')
    assert flagged(helper_asm("sync.l"), pre, '#include "local.h"') == {"f"}


@pytest.mark.parametrize("source", ['// #1', '/* # 2 */', 'const char *s = "#0";', '/*\n#line 2\n*/'])
def test_comments_and_strings_are_not_line_directives(flagged, source):
    assert flagged(helper_asm("sync.l"), source=source + "\n#include <hw.h>") == set()


@pytest.mark.parametrize("records", [
    '.stabs "x:1",128,0,0,0\n.stabn 192,0,0,$LBB2',
    '.stabs "x:r1",64,0,0,2\n.stabs "arg:p1",160,0,0,0',
    '.stabs "f:F1",36,0,0,f\n.stabn 224,0,0,$LBE2',
])
def test_other_debug_records_preserve_file_and_line(flagged, records):
    assert flagged(helper_asm("sync.l").replace("#APP", records + "\n#APP")) == set()


@pytest.mark.parametrize("record", ['.stabs "bad",100,0,0,', '.stabs "bad",132,0,0,', '.stabn 68,0,bad,$LM4'])
def test_malformed_location_invalidates_origin(flagged, record):
    assert flagged(helper_asm("sync.l").replace("#APP", record + "\n#APP")) == {"f"}


@pytest.mark.parametrize("prefix, suffix", [
    ("#APP\n#NO_APP", "#APP\n#NO_APP"),
    ("#APP\n.globl evil\n#NO_APP", "#APP\n.word 0\n#NO_APP"),
    ("#NO_APP", ""),
    ("", "#NO_APP"),
])
def test_top_level_markers_cannot_forge_compiler_functions(prefix, suffix):
    asm = f"{prefix}\n.ent evil\nevil:\njr $31\n.end evil\n{suffix}"
    assert functions_with_inline_asm(asm, functions("evil")) == {"evil"}


@pytest.mark.parametrize("instruction", [
    "sync.l", "sync\nsync.p\nei\ndi", "lqc2 $vf1,0($4)\nsqc2 $vf1,16($5)",
    "lq $6,0($5)\nsq $6, 0($4)", "lq $31,-32768($sp)", "sq $0,32767($30)",
    "lq $a2,-0x8000($v0)\nsq $a2,0x7fff($v1)",
    "qmtc2 $6,$vf8\nqmfc2.I $6,$vf9", "cfc2 $3,$vi1\nctc2 $4,$vi2",
    "vmulax.xyzw ACC,$vf1,$vf2x\nvaddq.xyz $vf2,$vf1,Q\nvwaitq",
])
def test_header_hardware_blocks_are_allowed(flagged, instruction):
    assert flagged(helper_asm(instruction)) == set()


@pytest.mark.parametrize("instruction", [
    "L: sync", "1:", "b 1f", "beq $4,$0,L", "bc2t L", "j L", "jr $31", "jal f", "jalr $3",
    "vcallms 0", "vcallmsr $vi27", "vunknown.xyz $vf1", "vadd.bad $vf1,$vf2,$vf3",
    "addiu $4,$4,1", "sw $4,0($5)", ".word 0", ".set noreorder",
    "lq $6,global($5)", "sq $6,label", "lq $6,32768($5)", "sq $6,-32769($4)",
    "lq $6,0x8000($4)", "sq $6,-0x8001($4)", "lq $vf1,0($4)", "sq $6,0($f1)",
    "lq $32,0($5)", "sq $6,0($32)", "lq $symbol,0($5)", "sq $6,0($symbol)",
    "lq $6,0($5)\njal f", "L: sq $6,0($4)", "lq $6,0($5)\naddiu $4,$4,16",
    "sync jal f", "lqc2 $vf1,global", "sqc2 $vf2,65536($5)", "vmaxq.xyz $vf1,$vf2,Q",
    "sync; jal f", "sync\njal f\nsync", "sync\n1: sync", "", "#APP\nsync",
])
def test_reject_non_hardware_even_in_sdk_header(flagged, instruction):
    assert flagged(helper_asm(instruction)) == {"f"}


@pytest.mark.parametrize("path", [
    "/build/src/test.c", "/build/src/test.cc", "/build/src/abe/ab_vu0.h", "/build/include/vu0_macro.h",
    "/build/src/include/sdk/hw.h", "/other/include/sdk/hw.h", "/build/include/sdk/../../src/hw.h",
])
def test_header_must_be_on_the_build_roots_list(flagged, path):
    assert flagged(helper_asm("sync.l").replace(SDK_HEADER, path),
                   PREPROCESSED.replace(SDK_HEADER, path)) == {"f"}


def test_require_matching_header_and_line_for_every_complete_block(flagged):
    good = helper_asm("sync.l")
    assert flagged(good, PREPROCESSED.split('# 1 "/build/src/test.c" 2')[0]) == {"f"}
    assert flagged(good, "") == {"f"}
    assert flagged(good, PREPROCESSED.replace(" 1\nstatic", "\nstatic")) == {"f"}
    assert flagged(good.replace("#APP", '.stabs "unknown",132,0,0,\n#APP')) == {"f"}
    assert flagged(good.replace("68,0,2,", "68,0,1,")) == {"f"}
    assert flagged(good.replace("#NO_APP", "#NO_APP\njal f\n#NO_APP")) == {"f"}
    assert flagged(good.replace("#NO_APP", "")) == {"f"}
    assert flagged(good.replace(".end f", "#APP\nsw $4,0($5)\n#NO_APP\n.end f")) == {"f"}
    assert flagged(good.replace(".end f", '.stabs "/build/src/test.c",132,0,0,$Ltext2\n'
                               '.stabn 68,0,2,$LM4\n#APP\nsync.l\n#NO_APP\n.end f')) == {"f"}
    assert flagged("#APP\n.ent f\nf:\nsync.l\n.end f\n#NO_APP") == {"f"}
    assert flagged(good.replace(".ent f", "")) == {"f"}


def test_call_to_a_static_function_through_the_section_symbol_resolves_by_its_name():
    # As the assembler emits it: `jal helper` becomes R_MIPS_26 against .text, addend = helper's offset,
    # and the compiler's NOTYPE marker gcc2_compiled. also sits at that offset.
    text_sym = ObjSymbol(".text", ".text", 0, 0, "section", True)
    marker = ObjSymbol("gcc2_compiled.", ".text", 0, 0, "notype", True)
    helper = ObjSymbol("helper", ".text", 0, 8, "func", True)
    user = ObjSymbol("user", ".text", 8, 8, "func", False)
    code = words(JR_RA, NOP, jal(0), NOP)
    obj = ObjectFile({".text": ObjSection(".text", code, 16, [Reloc(8, R_MIPS_26, text_sym)])},
                     [text_sym, marker, helper, user])
    helper_at = TEXT + 0x40  # elsewhere in retail: the check must not assume this object's layout
    retail_code = words(JR_RA, NOP, jal(helper_at), NOP)
    retail = Retail([Section(".text", TEXT, 0x100, retail_code + bytes(0x100 - len(retail_code)))],
                    [Symbol("user", TEXT + 8, True), Symbol("x", TEXT + 0x10, True), Symbol("helper", helper_at, True)])
    assert compare_function(obj, user, retail, TEXT + 8).status == EXACT


def test_hi_lo_paired_across_functions_by_the_assembler_resolves_inside_the_function():
    # Two functions load the same literal. GNU as pairs each %hi with an equal %lo, so the table can
    # pair the first function's %hi with the second function's %lo, and vice versa.
    rodata_sym = ObjSymbol(".rodata", ".rodata", 0, 0, "section", True)
    a = ObjSymbol("a", ".text", 0x00, 0x10, "func", False)
    b = ObjSymbol("b", ".text", 0x10, 0x10, "func", False)
    one = words(lui_v0(0), lwc1_f0_v0(0), JR_RA, NOP)
    table = [Reloc(0x00, R_MIPS_HI16, rodata_sym), Reloc(0x14, R_MIPS_LO16, rodata_sym),
             Reloc(0x10, R_MIPS_HI16, rodata_sym), Reloc(0x04, R_MIPS_LO16, rodata_sym)]
    obj = ObjectFile({".text": ObjSection(".text", one + one, 0x20, table),
                      ".rodata": ObjSection(".rodata", ONE_POINT_FIVE, 4, [])}, [rodata_sym, a, b])
    literal = RODATA + 0x10
    retail_one = words(lui_v0((literal + 0x8000) >> 16), lwc1_f0_v0(literal), JR_RA, NOP)
    retail_rodata = bytes(0x10) + ONE_POINT_FIVE
    retail = Retail([Section(".text", TEXT, 0x20, retail_one + retail_one),
                     Section(".rodata", RODATA, len(retail_rodata), retail_rodata)],
                    [Symbol("a", TEXT, True), Symbol("b", TEXT + 0x10, True)])
    assert compare_function(obj, a, retail, TEXT).status == EXACT
    assert compare_function(obj, b, retail, TEXT + 0x10).status == EXACT


RETAIL_SBSS = Section(".sbss", 0x003FC200, 0x6FC, None)  # the retail executable's .sbss


def bss_reference(name, *, local, map_symbols, retail_sections=()):
    """la $v0, <zero-initialized variable in .sbss>; the relocation is against the .sbss section symbol."""
    sbss_sym = ObjSymbol(".sbss", ".sbss", 0, 0, "section", True)
    variable = ObjSymbol(name, ".sbss", 0, 0, "notype", local)  # .lcomm/.comm style: NOTYPE, size 0
    target = 0x003FC46C
    addiu_v0_v0 = lambda imm: 0x24420000 | (imm & 0xFFFF)  # noqa: E731
    return check(words(lui_v0(0), JR_RA, addiu_v0_v0(0)),
                 words(lui_v0((target + 0x8000) >> 16), JR_RA, addiu_v0_v0(target)),
                 relocs=[Reloc(0, R_MIPS_HI16, sbss_sym), Reloc(8, R_MIPS_LO16, sbss_sym)],
                 symbols=[sbss_sym, variable], sections=[ObjSection(".sbss", None, 0x10, [])],
                 retail_symbols=map_symbols, retail_sections=retail_sections)


def test_global_variable_defined_here_resolves_by_its_name():
    res = bss_reference("gState", local=False, map_symbols=[Symbol("gState", 0x003FC46C, False)],
                        retail_sections=[RETAIL_SBSS])
    assert (res.status, res.notes) == (EXACT, [])


def test_a_global_defined_here_that_the_map_names_twice_is_located_by_the_object_layout():
    res = bss_reference("gState", local=False,
                        map_symbols=[Symbol("gState", 0x003BE710, False), Symbol("gState", 0x003FC46C, False)],
                        retail_sections=[RETAIL_SBSS])
    assert (res.status, res.notes) == (EXACT, [])
    misplaced = bss_reference("gState", local=False,
                              map_symbols=[Symbol("gState", 0x003BE710, False), Symbol("gState", 0x003FC46C, False)],
                              retail_sections=[Section(".data", 0x003FC200, 0x6FC, bytes(0x6FC))])
    assert misplaced.status == DIFFER


def test_static_variable_is_located_by_the_object_layout_not_by_a_map_name():
    # Static names are per file, and the map can attach one to another file's variable
    # (keyfsv.c's key_data_top: retail uses 0x003FC46C, the map says 0x0040C474).
    res = bss_reference("key_data_top", local=True, map_symbols=[Symbol("key_data_top", 0x0040C474, False)],
                        retail_sections=[RETAIL_SBSS])
    assert res.status == EXACT


def test_static_variable_that_retail_keeps_in_initialized_data_is_differ():
    res = bss_reference("m_instance", local=True, map_symbols=[Symbol("m_instance", 0x003FC46C, False)],
                        retail_sections=[Section(".data", 0x003FC200, 0x6FC, bytes(0x6FC))])
    assert res.status == DIFFER


@pytest.mark.parametrize("body", [
    "lqc2 $vf8,0($4)\nvmul.xyzw $vf5,$vf8,$vf8\nsqc2 $vf5,0($5)",
    "qmtc2 $6,$vf4\nvsqrt Q,$vf4x\nvwaitq\ncfc2 $6,$vi22",
])
def test_vu0_noreorder_needs_header_evidence_for_every_block(flagged, body):
    asm = helper_asm(".set noreorder\n" + body)
    assert flagged(asm) == set()
    assert flagged(asm.replace("68,0,2,", "68,0,1,")) == {"f"}
    assert flagged(asm, "") == {"f"}
    assert flagged(asm, source='#line 2 "hw.h"') == {"f"}
    assert flagged(asm.replace("#NO_APP", "#NO_APP\n#APP\n.set noreorder\n" + body + "\n#NO_APP")) == {"f"}


@pytest.mark.parametrize("body", [
    ".set noreorder", ".set noreorder\nvnop", ".set noreorder\nvwaitq",
    ".set noreorder\nsync.l", ".set noreorder\nlq $6,0($5)\nsq $6,0($4)",
    ".set noreorder\nlqc2 $vf8,0($4)\nsync", ".set noreorder\nlqc2 $vf8,0($4)\nlq $6,0($5)",
    ".set noreorder\n.set noreorder\nlqc2 $vf8,0($4)", "lqc2 $vf8,0($4)\n.set noreorder\nvwaitq",
    ".set reorder\nlqc2 $vf8,0($4)", ".set noat\nlqc2 $vf8,0($4)", ".set noreorder; vnop",
    ".set noreorder\nlqc2 $vf8,0($4)\n.set reorder", ".set noreorder\nlqc2 $vf8,0($4)\n.word 0",
    ".set noreorder\nlqc2 $vf8,0($4)\n1: vnop", ".set noreorder\nlqc2 $vf8,0($4)\nb 1f",
    ".set noreorder\nlqc2 $vf8,0($4)\nvcallms 0", ".set noreorder\nlqc2 $vf8,0($4)\nmtc1 $6,$f0",
    ".set noreorder\nlqc2 $vf8,0($4)\nmfc1 $6,$f0", ".set noreorder\nlqc2 $vf8,0($4)\naddiu $4,$4,1",
    ".set noreorder\nlqc2 $vf8,32768($4)", ".set noreorder\nlqc2 $vf8,global($4)",
])
def test_noreorder_rejects_non_vu0_and_extra_directives(flagged, body):
    assert flagged(helper_asm(body)) == {"f"}


@pytest.mark.parametrize("body", [
    "mfc0 $2, $12", "mfc0 $v0,$12",
    ".set noreorder\nlq $14, 0($21)\nsq $14, 0($23)",
])
def test_status_and_qword_copy_require_audited_header(flagged, body):
    asm = helper_asm(body)
    assert flagged(asm) == set()
    assert flagged(asm.replace("68,0,2,", "68,0,1,")) == {"f"}
    assert flagged(asm, "") == {"f"}
    assert flagged(asm, source='#line 2 "hw.h"') == {"f"}
    assert flagged(asm.replace("#NO_APP", "#NO_APP\n#APP\n" + body + "\n#NO_APP")) == {"f"}


@pytest.mark.parametrize("body", [
    "mfc0 $v0,$13", "mfc0 $32,$12", "mfc0 $f0,$12", "mfc0 $2,$12,1", "mfc0 $2,Status",
    "mtc0 $2,$12", "mfc0 $2,$12\nmfc0 $3,$12", "di\nmfc0 $2,$12", "mfc0 $2,$12\nsync.p",
    "mfc0 $2,$12; nop", ".set noreorder\nmfc0 $2,$12", "mfc0 $2,$12\nb 1f",
    ".set noreorder\nlq $14,0($4)", ".set noreorder\nsq $14,0($4)\nlq $14,0($5)",
    ".set noreorder\nlq $14,16($4)\nsq $14,0($5)", ".set noreorder\nlq $14,0($4)\nsq $14,-16($5)",
    ".set noreorder\nlq $14,0($4)\nsq $15,0($5)", ".set noreorder\nlq $13,0($4)\nsq $14,0($5)",
    ".set noreorder\nlq $14,0($4)\nsq $14,0($vf1)", ".set noreorder\nlq $14,0($32)\nsq $14,0($5)",
    ".set noreorder\nlq $14,foo($4)\nsq $14,0($5)", ".set noreorder\nlq $14,0($4)\nsq $14,0($5)\nvnop",
    ".set noreorder\nlq $14,0($4)\nsq $14,0($5)\n.set reorder",
    "sync\n.set noreorder\nlq $14,0($4)\nsq $14,0($5)",
])
def test_status_or_qword_with_extra_operations_or_wrong_operands_is_flagged(flagged, body):
    assert flagged(helper_asm(body)) == {"f"}


SQRT_TRANSFER = "mfc1 $6, $f0\nqmtc2 $6, $vf4\nvsqrt Q, $vf4x\nvwaitq\ncfc2 $6, $vi22\nmtc1 $6, $f0"


def test_only_the_complete_sqrt_transfer_in_a_header_is_allowed(flagged):
    asm = helper_asm(SQRT_TRANSFER)
    assert flagged(asm) == set()
    assert flagged(asm.replace("68,0,2,", "68,0,1,")) == {"f"}
    assert flagged(asm, "") == {"f"}
    assert flagged(asm, source='#line 2 "hw.h"') == {"f"}
    assert flagged(asm.replace("#NO_APP", "#NO_APP\n#APP\n" + SQRT_TRANSFER + "\n#NO_APP")) == {"f"}


@pytest.mark.parametrize("body", [
    "mfc1 $6, $f0", "mtc1 $6, $f0", "mfc1 $6, $f0\nmtc1 $6, $f0",
    *["\n".join(line for j, line in enumerate(SQRT_TRANSFER.splitlines()) if j != i) for i in range(6)],
    SQRT_TRANSFER.replace("$6", "$7"), SQRT_TRANSFER.replace("$f0", "$f1"),
    SQRT_TRANSFER.replace("$vf4", "$vf5"), SQRT_TRANSFER.replace("$vf4x", "$vf4y"),
    SQRT_TRANSFER.replace("$vi22", "$vi21"), SQRT_TRANSFER.replace("vsqrt", "vrsqrt"),
    SQRT_TRANSFER.replace("vwaitq", "vnop"), SQRT_TRANSFER.replace("vwaitq", "vwaitq\nvwaitq"),
    SQRT_TRANSFER.replace("vwaitq\ncfc2 $6, $vi22", "cfc2 $6, $vi22\nvwaitq"),
    ".set noreorder\n" + SQRT_TRANSFER, "sync.p\n" + SQRT_TRANSFER,
    SQRT_TRANSFER + "\nvnop", SQRT_TRANSFER + ";nop", SQRT_TRANSFER + "\n" + SQRT_TRANSFER,
])
def test_sqrt_transfer_rejects_other_operands_operations_and_order(flagged, body):
    assert flagged(helper_asm(body)) == {"f"}


@pytest.mark.parametrize("body", [
    "syscall 0", "syscall 1", "syscall $3", "syscall\nsyscall", "syscall; nop", ".set noreorder\nsyscall",
    "sync.p\nsyscall", "li $3, 1\nsyscall", "syscall\njr $31", "syscall\nsync.p", "syscall\n#NO_APP\n#APP\nsyscall",
])
def test_syscall_rejects_operands_directives_and_extra_instructions(tmp_path, flagged, body):
    header = tmp_path / "include/sdk/ee_syscall.h"
    header.write_text('static inline void trap(void) {\n    __asm__ volatile("syscall");\n}\n')
    cpp = PREPROCESSED.replace("hw.h", "ee_syscall.h").replace("sync.l", "syscall")
    assert flagged(helper_asm(body).replace("hw.h", "ee_syscall.h"), cpp) == {"f"}


def test_syscall_requires_the_audited_header_and_its_line_records(tmp_path, flagged):
    (tmp_path / "include/sdk/ee_syscall.h").write_text(
        'static inline void trap(void) {\n    __asm__ volatile("syscall");\n}\n')
    cpp = PREPROCESSED.replace("hw.h", "ee_syscall.h").replace("sync.l", "syscall")
    asm = helper_asm("syscall").replace("hw.h", "ee_syscall.h")
    assert flagged(asm, cpp) == set()
    assert flagged(helper_asm("syscall")) == {"f"}
    assert flagged(asm, PREPROCESSED) == {"f"}
    assert flagged(asm.replace(",0,2,", ",0,1,"), cpp) == {"f"}
    assert flagged(asm.replace(".end f", ".stabn 68,0,2,$LM3\n#APP\nsyscall\n#NO_APP\n.end f"), cpp) == {"f"}


@pytest.mark.parametrize("header,body", [
    ("ee_vu0_geometry.h", "cfc2 $2, $vi16\nandi $2, $2, 0xC0"),
    ("ee_vu0_geometry.h", "sqc2 $vf7, 0($4)\nsqc2 $vf8, 0($5)\nnop"),
    ("ee_qword.h", "sd $6, 0($4)\npexew $6, $6\nsw $6, 8($4)"),
    ("ee_qword.h", "sd $7, 16($4)\npexew $7, $7\nsw $7, 24($4)"),
    ("ee_qword.h", "sd $8, 32($4)\npexew $8, $8\nsw $8, 40($4)"),
])
def test_geometry_blocks_require_exact_instructions_and_provenance(tmp_path, flagged, header, body):
    literal = body.replace("\n", "\\n")
    (tmp_path / "include/sdk" / header).write_text(
        'static inline void fence(void) {\n    __asm__ volatile("' + literal + '");\n}\n')
    cpp = PREPROCESSED.replace("hw.h", header).replace("sync.l", literal)
    asm = helper_asm(body).replace("hw.h", header)
    assert flagged(asm, cpp) == set()
    assert flagged(asm) == {"f"}
    assert flagged(helper_asm(body)) == {"f"}
    assert flagged(asm.replace("68,0,2", "68,0,3"), cpp) == {"f"}
    for altered in (body + "\nsync", "vnop\n" + body, ".set noreorder\n" + body,
                    "\n".join(reversed(body.splitlines())), body + "; nop", body + "\n" + body):
        assert flagged(asm.replace(body, altered), cpp) == {"f"}


@pytest.mark.parametrize("body", [
    "andi $2, $2, 0xC0", "cfc2 $3, $vi16\nandi $3, $3, 0xC0",
    "cfc2 $2, $vi17\nandi $2, $2, 0xC0", "cfc2 $2, $vi16\nandi $2, $2, 0x80",
    "nop", "sqc2 $vf7, 0($4)\nnop", "sqc2 $vf7, 0($4)\nsqc2 $vf8, 16($4)\nnop",
    "sqc2 $vf7, 0($4)\nsqc2 $vf9, 0($5)\nnop", "sqc2 $vf7, 0($4)\nsqc2 $vf8, 0($5)\nnop\nnop",
    "sd $6, 0($4)", "pexew $6, $6", "sw $6, 8($4)",
    "sd $6, 0($4)\npexew $7, $6\nsw $6, 8($4)", "sd $6, 0($4)\npexew $6, $6\nsw $6, 12($4)",
    "sd $7, 0($4)\npexew $7, $7\nsw $7, 8($4)", "sd $8, 32($5)\npexew $8, $8\nsw $8, 40($5)",
    "sd $9, 48($4)\npexew $9, $9\nsw $9, 56($4)",
])
def test_geometry_blocks_reject_partial_or_changed_operations(tmp_path, flagged, body):
    header = "ee_qword.h" if body.startswith(("sd ", "pexew ", "sw ")) else "ee_vu0_geometry.h"
    literal = body.replace("\n", "\\n")
    (tmp_path / "include/sdk" / header).write_text(
        'static inline void fence(void) {\n    __asm__ volatile("' + literal + '");\n}\n')
    cpp = PREPROCESSED.replace("hw.h", header).replace("sync.l", literal)
    assert flagged(helper_asm(body).replace("hw.h", header), cpp) == {"f"}
