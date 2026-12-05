"""The Phantasy Reverie Series index reads ILSpy's C# declarations and pairs them with the demo and the map."""

import json

from kl2lib.prs import COLUMNS, demo_files, index, parse_cs

SOURCE = """using System;

namespace App.Klonoa2;

public static class Game
{
\tpublic enum MODE
\t{
\t\tMODE_A,
\t\tMODE_B = 4
\t}

\tprivate class TBL
\t{
\t\tpublic int top;

\t\tpublic short[] nsector = new short[2];
\t}

\tpublic const int SE_MAX = 32;

\tprivate static TBL[] Tbl = new TBL[2]
\t{
\t\tnew TBL(),
\t\tnew TBL()
\t};

\tprivate static int mV;

\tpublic static int Count => mV;

\tpublic static void hInit(int no, ref float vol)
\t{
\t\tPRINTF($"hInit {no:d} {{\\n");
\t\tif (no > 0)
\t\t{
\t\t\tmV = '{';
\t\t}
\t}

\tprivate static int hMain()
\t{
\t\treturn 0;
\t}

\tpublic delegate int delegateFunc(OBJWORK objw);

\tpublic static Dictionary<string, List<int[]>> GetTable(int no)
\t{
\t\treturn null;
\t}
}
"""


def test_declarations_keep_their_container_kind_type_value_and_line():
    got = [(d.container, d.kind, d.name, d.type, d.value, d.line) for d in parse_cs(SOURCE, "Game.cs")]
    assert got == [
        ("", "type", "Game", "class", "", 5),
        ("Game", "type", "MODE", "enum", "", 7),
        ("Game.MODE", "enumval", "MODE_A", "", "", 9),
        ("Game.MODE", "enumval", "MODE_B", "", "4", 10),
        ("Game", "type", "TBL", "class", "", 13),
        ("Game.TBL", "field", "top", "int", "", 15),
        ("Game.TBL", "field", "nsector", "short[]", "new short[2]", 17),
        ("Game", "const", "SE_MAX", "int", "32", 20),
        ("Game", "field", "Tbl", "TBL[]", "new TBL[2]", 22),
        ("Game", "field", "mV", "int", "", 28),
        ("Game", "property", "Count", "int", "", 30),
        ("Game", "method", "hInit", "void (int no, ref float vol)", "", 32),
        ("Game", "method", "hMain", "int ()", "", 41),
        ("Game", "delegate", "delegateFunc", "int (OBJWORK objw)", "", 46),
        ("Game", "method", "GetTable", "Dictionary<string, List<int[]>> (int no)", "", 48),
    ]


def test_an_unattributed_member_takes_the_demo_file_its_neighbours_share():
    decls = parse_cs(SOURCE, "Game.cs")
    demo = {"SE_MAX": {"h_sound.c"}, "mV": {"h_sound.c"}, "Count": {"h_main.c"}, "hMain": {"h_main.c"},
            "TBL": {"h_str.c"}}
    rows = {r[5]: r for r in index(decls, demo, {"mV": [0x003FC0C8]})}
    assert COLUMNS[6:] == ("type", "value", "demo_file", "map", "near_file")
    assert rows["Tbl"][8:] == ("", "", "h_sound.c")  # between two h_sound.c data members
    assert rows["mV"][8:] == ("h_sound.c", "0x003FC0C8", "")
    assert rows["hInit"][8:] == ("", "", "h_main.c")  # code members form their own sequence
    assert rows["hMain"][8:] == ("h_main.c", "", "")
    assert rows["MODE"][10] == ""  # first in its sequence: one side is not enough


def test_demo_names_map_to_their_files_under_src(tmp_path):
    db = {"source_files": [{"name": "/home/hoshino/trial/src/hoshino/h_str.c", "functions": [0], "global_variables": [0]},
                           {"name": "/home/hoshino/lib/sce/ee/lib/crt0.s", "functions": [1]}],
          "functions": [{"name": "hPptGetFrame"}, {"name": "_start"}], "global_variables": [{"name": "PptTable"}]}
    (tmp_path / "demo.json").write_text(json.dumps(db), encoding="utf-8")
    assert demo_files(tmp_path / "demo.json") == {"hPptGetFrame": {"hoshino/h_str.c"}, "PptTable": {"hoshino/h_str.c"},
                                                  "_start": {"/home/hoshino/lib/sce/ee/lib/crt0.s"}}


def test_only_static_members_take_a_demo_file_by_name():
    # The demo names functions and globals; a struct's instance field, an enum value or a type that shares
    # such a name is not that global (the index once gave hEvTBODY.Rot take/view.c's global Rot).
    source = """public static class Game
{
\tpublic enum MODE
\t{
\t\tRot
\t}

\tpublic class hEvTBODY
\t{
\t\tpublic float[] Rot = new float[4];
\t}

\tpublic class HR_PREAD
\t{
\t\tpublic static int p128c;
\t}

\tpublic static float[] Rot = new float[4];
}
"""
    demo = {"Rot": {"take/view.c"}, "p128c": {"harada/hr_pread.c"}}
    got = [(r[3], r[5], r[8]) for r in index(parse_cs(source, "Game.cs"), demo, {})]
    assert got == [("", "Game", ""), ("Game", "MODE", ""), ("Game.MODE", "Rot", ""), ("Game", "hEvTBODY", ""),
                   ("Game.hEvTBODY", "Rot", ""), ("Game", "HR_PREAD", ""), ("Game.HR_PREAD", "p128c", "harada/hr_pread.c"),
                   ("Game", "Rot", "take/view.c")]
