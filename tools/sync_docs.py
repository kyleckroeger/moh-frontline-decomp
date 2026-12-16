#!/usr/bin/env python3
"""Regenerate the figures and the unit index in the docs from the verified snapshot.

Run after `progress_report.py --capture` and `port_manifest.py`. `--check` changes nothing and fails if
a document is out of date; the tests run it, so CI catches docs left behind. It
reads only tracked files, so it needs neither the game nor the compilers. Prose
stays hand-written: only text between `<!-- sync_docs:NAME -->` markers is generated.
A unit's description in Game.md is the opening comment of its source file.
"""
import argparse
import json
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CONFIG = "config/GMFE69"


def remaining(snapshot):
    """Functions of the original that no accepted unit covers, as (file, name, size)."""
    return [(unit.get("file_name") or "?", r.get("name") or "", r["size"])
            for unit in snapshot["code_map"]["units"] for r in unit["ranges"] if r.get("kind") == "function"]


def categories(snapshot):
    result = defaultdict(lambda: {"bytes": 0, "functions": 0, "units": 0, "compilers": set()})
    for unit in snapshot["units"]:
        entry = result[unit["category"]]
        entry["bytes"] += unit["code_bytes"]
        entry["functions"] += unit["functions"]
        entry["units"] += 1
        entry["compilers"].add(unit["compiler_version"])
    return result


def compilers(entry):
    return ", ".join(f"`GC/{v}`" for v in sorted(entry["compilers"]))


def non_code_bytes():
    """Bytes of the executable sections left out of the total (project.json's progress.non_code)."""
    project = json.loads((ROOT / "config/GMFE69/project.json").read_text())
    return sum(r["size"] for r in project["progress"]["non_code"])


def left_over(snapshot):
    rows = remaining(snapshot)
    if rows:
        return f"{len(rows)} functions ({sum(r[2] for r in rows):,} bytes) are not exact: " + ", ".join(f"`{r[1]}`" for r in rows) + "."
    return "Every function is exact."


def status_block(snapshot):
    p, c = snapshot["progress"], categories(snapshot)
    game, lib = c["reconstructed_game"], c["restored_library"]
    return f"""**{p['matching_code_bytes']:,} of {p['total_executable_code_bytes']:,} code bytes ({p['percent']:.2f}%)** are built from source and identical to the original in the complete-image comparison: {p['matching_functions']:,} functions in {len(snapshot['units']):,} units. {left_over(snapshot)}

| Category | Code bytes | Functions | Units | Compilers |
| --- | ---: | ---: | ---: | --- |
| `reconstructed_game` (game code and EA libraries) | {game['bytes']:,} | {game['functions']:,} | {game['units']:,} | {compilers(game)} |
| `restored_library` (Dolphin SDK, Metrowerks runtime and C library, MetroTRK) | {lib['bytes']:,} | {lib['functions']:,} | {lib['units']:,} | {compilers(lib)} |

The total leaves out {non_code_bytes()} bytes of `.init` and `.text` that are not code: two tables the linker writes and alignment padding, listed in `config/GMFE69/project.json` and checked by the build."""


def remaining_block(root):
    """Data no unit defines, by section, from the port manifest (tools/port_manifest.py)."""
    manifest = json.loads((root / "progress/GMFE69.port_manifest.json").read_text())
    total, missing = Counter(), Counter()
    for _, size, _, section, source in manifest["data"]:
        total[section] += size
        if source == "original":
            missing[section] += size
    lines = [f"**{manifest['data_bytes_owned']:,} of {manifest['data_bytes_total']:,} bytes of data symbols** are defined by source. The other "
             f"{manifest['data_bytes_total'] - manifest['data_bytes_owned']:,} bytes come from the original:", "",
             "| Section | From the original | In the section's symbols |", "| --- | ---: | ---: |"]
    lines += [f"| `{s}` | {n:,} | {total[s]:,} |" for s, n in sorted(missing.items(), key=lambda x: -x[1]) if n]
    return "\n".join(lines)


def replace_block(text, name, body):
    pattern = re.compile(rf"(<!-- sync_docs:{name} -->\n).*?(\n<!-- /sync_docs:{name} -->)", re.S)
    if not pattern.search(text):
        raise ValueError(f"Missing sync_docs:{name} markers")
    return pattern.sub(lambda m: m.group(1) + body + m.group(2), text)


# Game.md unit index ----------------------------------------------------------

# Descriptions of units whose source has no opening comment, or opens with a licence notice. A comment in the source wins.
NOTES = {
    "src/ea/SNDI_mult16.c": "SNDI_findmult16: a prime-based length rounded to a multiple of 16.",
    "src/ea/cpudetect.cpp": "CPU_detect: fills the CPU information record from the bus clock word at 0x800000fc.",
    "src/ea/getbits.cpp": "MPEG-2 decoder: the bit reader, over a buffer in memory (no refills or file reading).",
    "src/ea/getblk.cpp": "MPEG-2 decoder: the DCT coefficient decoders, with coefficients scaled for the game's IDCT.",
    "src/ea/gethdr.cpp": "MPEG-2 decoder: the sequence, picture and slice header parsers.",
    "src/ea/getpic.cpp": "MPEG-2 decoder: picture decoding and the frame buffers, around the game's MPC_CODEC_INTERNAL frame objects.",
    "src/ea/getvlc.cpp": "MPEG-2 decoder: the variable-length code tables and their readers.",
    "src/ea/idct.cpp": "MPEG-2 decoder: the clip table of the fast IDCT (the transform itself is gc_idct.cpp).",
    "src/ea/motion.cpp": "MPEG-2 decoder: motion vector decoding.",
    "src/ea/rcmp_mpc_codec_chunk_types.cpp": "Looks a chunk type up in the movie codec's table, whose one entry is 'MPCh'.",
    "src/ea/recon.cpp": "MPEG-2 decoder: motion compensation for frame and field pictures.",
    "src/ea/sexithndl.c": "SNDREAL_exithandler: shuts the sound system down at exit (SNDSYS_restore).",
    "src/game/bsobject.cpp": "Behaviour-script objects: creation from a script class, event triggering, updating and destruction.",
    "src/game/dmgeom.cpp": "Dynamic mesh geometry: node states and the part list built from them.",
    "src/game/sound.cpp": "The game's sound: music, streams, one-shot, impact and animation sounds, and loading and updating the AEMS sound banks.",
}


def unit_functions(unit):
    return sorted(unit["functions"] + unit.get("label_functions", []), key=lambda f: int(f["address"], 16))


def unit_address(unit):
    """A unit's first function, or a data-only unit's first data section."""
    functions = unit_functions(unit)
    return functions[0]["address"] if functions else unit["sections"][0]["address"]


def short_name(name):
    m = re.match(r"(.+?)__(?:\d|F|C|Q)", name)
    return m[1] if m and m[1] else name


def opening_comment(root, source):
    """The first paragraph of a source's opening comment, when it describes the code."""
    text = (root / source).read_text(errors="replace").lstrip()
    out = []
    if text.startswith("/*"):
        out = [x.strip(" *") for x in text[2:text.index("*/")].split("\n")]
    else:
        for line in text.split("\n"):
            if not line.startswith("//"):
                break
            part = line[2:].strip()
            if not part and out:
                break
            out.append(part)
    s = re.sub(r"\s+", " ", " ".join(x for x in out if x)).replace("|", "\\|")
    if re.search(r"notice|copyright|\(c\) ", s, re.I) or len(s) < 15:
        return ""
    s = re.sub(r"^A fragment of \S+( \([^)]*\))?\s*[:,.]?\s*", "", s)
    s = re.sub(r"^" + re.escape(source.split("/")[-1]) + r"( \([^)]*\))?\s*[:,.]\s*", "", s, flags=re.I)
    s = re.sub(r" \(0x[0-9a-f]+ ?(\.\.|-) ?0x[0-9a-f]+\)", "", s)
    s = re.sub(r"(^|, )(the (whole file|(start|end) of (the file|\S+))( in one unit)?)( \(0x[^)]*\))?\s*(?=[:,.])", "", s, count=1, flags=re.I)
    s = re.sub(r"^\s*[:,.]\s*", "", s)
    if re.match(r"[a-z]+\b(?![._:(])", s):
        s = s[0].upper() + s[1:]
    if len(s) <= 320:
        return s
    cuts = [m.end() for m in re.finditer(r"[.;:](?=\s)", s)
            if m.end() <= 320 and s[:m.end()].count("(") == s[:m.end()].count(")")]
    if cuts and cuts[-1] > 80:
        return s[:cuts[-1]].rstrip(";:") + ("" if s[cuts[-1] - 1] == "." else ".")
    return s[:320].rsplit(" ", 1)[0] + " …"


def describe(root, unit):
    note = re.sub(r"([_*<])", lambda m: {"<": "&lt;"}.get(m[1], "\\" + m[1]), opening_comment(root, unit["source"]) or NOTES.get(unit["source"], ""))
    if not note:
        names = list(dict.fromkeys(short_name(f["name"]) for f in unit_functions(unit)))
        note = "Functions: " + ", ".join(f"`{n}`" for n in names[:8]) + (f" and {len(names) - 8} more" if len(names) > 8 else "") + "."
    return note


def index_block(root, units, folder):
    lines = ["| File | Functions | Bytes | Address | What it is |", "| --- | ---: | ---: | --- | --- |"]
    for unit in sorted((u for u in units if u["source"].startswith(folder + "/")), key=lambda u: int(unit_address(u), 16)):
        base, original = unit["source"].split("/")[-1], unit.get("original_file")
        cell = f"`{base}`" + (f" (`{original}`)" if original and original != base else "")
        functions = unit_functions(unit)
        lines.append(f"| {cell} | {len(functions)} | {sum(f['size'] for f in functions):,} | `{unit_address(unit)}` | {describe(root, unit)} |")
    return "\n".join(lines)


def expected(root=ROOT):
    snapshot = json.loads((root / "progress/GMFE69.snapshot.json").read_text())
    project = json.loads((root / CONFIG / "project.json").read_text())
    units = [json.loads((root / CONFIG / name).read_text()) for name in project["units"]]
    game = (root / "docs/Game.md").read_text()
    for name, folder in (("game_units", "src/game"), ("ea_units", "src/ea")):
        game = replace_block(game, name, index_block(root, units, folder))
    return {
        "README.md": replace_block((root / "README.md").read_text(), "status", status_block(snapshot)),
        "docs/Remaining.md": replace_block((root / "docs/Remaining.md").read_text(), "data", remaining_block(root)),
        "docs/Game.md": game,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Fail if a document is out of date; change nothing")
    args = parser.parse_args()
    stale = []
    for name, text in expected().items():
        if (ROOT / name).read_text() != text:
            stale.append(name)
            if not args.check:
                (ROOT / name).write_text(text)
    if args.check and stale:
        sys.exit("Out of date: " + ", ".join(stale) + " (run python3 tools/sync_docs.py)")
    print("Updated: " + ", ".join(stale) if stale else "Docs are current")


if __name__ == "__main__":
    main()
