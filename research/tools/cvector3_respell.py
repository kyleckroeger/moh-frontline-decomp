#!/usr/bin/env python3
"""cvector3_respell.py: re-spell a source's CVector3 field uses for the union storage of
include/game/CVector3.h (question 17 (B), design U4: `d.v[i]`, Set alone through `d.c`).

Type-exact: clang++ parses the file (its own CVector3 view included) and every MemberExpr that
names a field x/y/z/w of a record called CVector3 or CVector3Base is rewritten in place
(`v.x` -> `v.d.v[0]`; an implicit-this `x` -> `d.v[0]`). Other structs' x/y/z are never touched.
Only the file itself is rewritten (headers are already spelled d.v). Used by try_header.py for
CVector3 own views (hC6, 2026-12-07; the bulk rewrite of the landing was scratch/port1/hC4/extract.py
+ apply.py, the same method over every includer).

    cvector3_respell.py SOURCE [-I DIR]... [--write]   prints the number of sites (and writes)
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile

PRELUDE = """double __fabs(double);
float __fabsf(float);
double __frsqrte(double);
float __fres(float);
double __fnabs(double);
double __fsel(double,double,double);
void __dcbz(void*,int);
void __dcbf(void*,int);
void __sync(void);
unsigned int __cntlzw(unsigned int);
"""
RECORDS = {"CVector3", "CVector3Base"}
FIELDS = ("x", "y", "z", "w")


def available():
    return shutil.which("clang++") is not None


def uses(path, include_dirs):
    """(offset, name) of every CVector3 field use spelled in PATH itself."""
    with tempfile.NamedTemporaryFile("w", suffix=".h", delete=False) as f:
        f.write(PRELUDE)
        prelude = f.name
    try:
        cmd = ["clang++", "-fsyntax-only", "-target", "powerpc-unknown-eabi", "-std=gnu++98", "-fms-extensions",
               "-fdeclspec", "-w", "-ferror-limit=0", "-nostdinc", "-include", prelude]
        cmd += ["-I" + d for d in include_dirs]
        cmd += ["-Xclang", "-ast-dump=json", path]
        p = subprocess.run(cmd, capture_output=True, text=True, timeout=300)
    finally:
        os.unlink(prelude)
    if not p.stdout.strip():
        return []
    ast = json.loads(p.stdout)
    fields = set()
    cur = [None]
    found = []

    def loc(d):
        if "file" in d:
            cur[0] = d["file"]

    def walk(n, rec=None):
        if isinstance(n, list):
            for x in n:
                walk(x, rec)
            return
        if not isinstance(n, dict):
            return
        if "offset" in n and "tokLen" in n:
            loc(n)
            return
        kind = n.get("kind")
        if kind in ("CXXRecordDecl", "RecordDecl"):
            rec = n.get("name")
        if kind == "FieldDecl" and rec in RECORDS and n.get("name") in FIELDS:
            fields.add(n["id"])
        at = None
        for k, v in list(n.items()):
            if k == "range" and kind == "MemberExpr":
                walk(v.get("begin", {}))
                e = v.get("end", {})
                if "spellingLoc" in e:
                    walk(e["spellingLoc"])
                    at = (cur[0], e["spellingLoc"].get("offset"))
                    walk(e["expansionLoc"])
                else:
                    walk(e)
                    at = (cur[0], e.get("offset"))
                continue
            if isinstance(v, (dict, list)):
                walk(v, rec)
        if kind == "MemberExpr" and at and at[1] is not None:
            found.append((at, n.get("referencedMemberDecl"), n.get("name")))

    walk(ast)
    # fields are known only once the whole tree is walked: filter at the end
    return sorted({(off, name) for (f, off), ref, name in found
                   if ref in fields and f and os.path.exists(f) and os.path.samefile(f, path)})


def respell(text_bytes, sites):
    b = bytearray(text_bytes)
    n = 0
    for off, name in sorted(sites, reverse=True):
        tok = name.encode()
        after = b[off + len(tok):off + len(tok) + 1]
        if b[off:off + len(tok)] != tok or after.isalnum() or after == b"_":
            continue
        b[off:off + len(tok)] = b"d.v[%d]" % FIELDS.index(name)
        n += 1
    return bytes(b), n


def respell_file(path, include_dirs, out=None):
    """Rewrite PATH (or write the result to OUT); returns the number of sites rewritten."""
    data = open(path, "rb").read()
    new, n = respell(data, uses(path, include_dirs))
    if n:
        open(out or path, "wb").write(new)
    return n


def main():
    args = sys.argv[1:]
    write = "--write" in args
    args = [a for a in args if a != "--write"]
    path, incs = args[0], []
    i = 1
    while i < len(args):
        if args[i] == "-I":
            incs.append(args[i + 1])
            i += 2
        else:
            incs.append(args[i][2:] if args[i].startswith("-I") else args[i])
            i += 1
    if write:
        print(respell_file(path, incs))
    else:
        print(len(uses(path, incs)))


if __name__ == "__main__":
    main()
