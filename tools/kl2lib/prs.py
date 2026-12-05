"""Phantasy Reverie Series: the port's declarations, read from ILSpy's C# output of Assembly-CSharp.dll.

The port is auxiliary evidence (AGENTS.md): a name, type or neighbour found here is a lead for a map,
header or source change, never proof. Decide each change on retail bytes, as for the demo.
"""

import json
import re
from dataclasses import dataclass
from pathlib import Path

# Assembly-CSharp.dll of Steam build 20629963 (docs/research.md, Phantasy Reverie Series).
PRS_DLL_SHA1 = "b9ce3deedec1db1dc36c39ff96e8cd4680c66609"

_MODS = r"(?:(?:public|private|internal|protected|static|readonly|const|unsafe|new|extern|sealed|abstract|override|virtual|partial)\s+)"
_TYPE_DECL = re.compile(_MODS + r"*(?P<kind>class|struct|enum|interface)\s+(?P<name>\w+)")
_MEMBER = re.compile(_MODS + r"+(?P<delegate>delegate\s+)?(?P<type>[\w.]+(?:<.*?>)?(?:\[[, ]*\])*\??)"
                     r"\s+(?P<name>\w+)\s*(?P<rest>.*)$")
_STRINGS = re.compile(r"""@"(?:[^"]|"")*"|\$?"(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)*'""")


@dataclass
class Decl:
    path: str
    line: int
    container: str  # enclosing types joined by '.', '' at the top level
    kind: str  # type, enumval, field, const, property, method, delegate
    name: str
    type: str  # field type; for a method "RET (PARAMS)"; for a type its keyword
    value: str  # initializer or enum value written on the declaration's line, else ''
    static: bool = False  # declared static or const: the port's functions and globals; struct fields are not


def parse_cs(text: str, path: str) -> list[Decl]:
    """Declarations of one ILSpy-generated file, in file order. ILSpy writes one declaration per line and
    keeps each type's members in metadata order, so their order is the order the port compiled them."""
    out, stack, depth, pending = [], [], 0, None  # stack: (depth of the type's body, kind, name)
    for n, raw in enumerate(text.splitlines(), 1):
        code = _STRINGS.sub('""', raw).split("//")[0].strip()
        inside = stack and stack[-1][0] == depth
        if code and not code.startswith(("[", "{", "}")) and (inside or depth == 0):
            container = ".".join(s[2] for s in stack)
            if m := _TYPE_DECL.match(code):
                out.append(Decl(path, n, container, "type", m["name"], m["kind"], ""))
                pending = (m["kind"], m["name"])
            elif inside and stack[-1][1] == "enum":
                name, _, value = code.rstrip(",").partition("=")
                out.append(Decl(path, n, container, "enumval", name.strip(), "", value.strip()))
            elif inside and (m := _MEMBER.match(code)):
                rest, static = m["rest"], bool(re.match(r"(?:\w+\s+)*(?:static|const)\s", code))
                if rest.startswith("("):
                    params = rest[1:rest.rfind(")")]
                    kind = "delegate" if m["delegate"] else "method"
                    out.append(Decl(path, n, container, kind, m["name"], f"{m['type']} ({params})", "", static))
                elif rest.startswith(("=>", "{")) or not rest:
                    out.append(Decl(path, n, container, "property", m["name"], m["type"], "", static))
                else:
                    value = rest[1:].strip().rstrip(";").strip() if rest.startswith("=") else ""
                    kind = "const" if re.match(r"(?:\w+\s+)*const\s", code) else "field"
                    out.append(Decl(path, n, container, kind, m["name"], m["type"], value, static))
        for ch in code:
            if ch == "{":
                depth += 1
                if pending:
                    stack.append((depth, *pending))
                    pending = None
            elif ch == "}":
                if stack and stack[-1][0] == depth:
                    stack.pop()
                depth -= 1
    return out


COLUMNS = ("order", "path", "line", "container", "kind", "name", "type", "value", "demo_file", "map", "near_file")
_GROUP = {"field": "data", "const": "data", "method": "code", "property": "code"}


def index(decls: list[Decl], demo_file_of: dict[str, set[str]], map_of: dict[str, list[int]]) -> list[tuple]:
    """One row per declaration (COLUMNS). `near_file` is the demo file of the nearest members with one demo
    file before and after it, among the same container's data, code, types or enum values, when both
    sides agree: an inference from the port's order, which follows the original files (docs/research.md).
    Only static members take a demo file by name: the demo names functions and globals, so a struct field,
    enum value or type that shares a global's name is not that global."""
    files = [sorted(demo_file_of.get(d.name, ())) if d.static else [] for d in decls]
    near = [""] * len(decls)
    seqs = {}
    for i, d in enumerate(decls):
        seqs.setdefault((d.container, _GROUP.get(d.kind, d.kind)), []).append(i)
    for seq in seqs.values():
        known = [k for k, i in enumerate(seq) if len(files[i]) == 1]
        for a, b in zip(known, known[1:]):
            if files[seq[a]] == files[seq[b]]:
                for i in seq[a + 1:b]:
                    if not files[i]:
                        near[i] = files[seq[a]][0]
    return [(i, d.path, d.line, d.container, d.kind, d.name, d.type, d.value, ",".join(files[i]),
             ",".join(f"0x{a:08X}" for a in map_of.get(d.name, ())), near[i]) for i, d in enumerate(decls)]


def demo_files(json_path: Path) -> dict[str, set[str]]:
    """Name -> the demo source files that define a function or global of that name (ccc's `stdump json`),
    as paths under `src/` where they are game files, e.g. 'hoshino/h_str.c'."""
    db = json.loads(json_path.read_text(encoding="utf-8"))
    out = {}
    for s in db["source_files"]:
        name = s["name"].split("/src/", 1)[-1]
        for key, table in (("functions", "functions"), ("global_variables", "global_variables")):
            for i in s.get(key, []):
                out.setdefault(db[table][i]["name"], set()).add(name)
    return out


def scan(src: Path) -> list[Decl]:
    """Every declaration of the port's Klonoa 2 code: ILSpy's project folders `App.Klonoa2*` under `src`."""
    decls = []
    for path in sorted(src.glob("App.Klonoa2*/*.cs")):
        decls += parse_cs(path.read_text(encoding="utf-8-sig"), path.relative_to(src).as_posix())
    return decls
