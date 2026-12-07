"""Hand-built compiler objects for tests whose units were merged away.

A fixture (tests/fixtures/*.object.json) describes a relocatable PowerPC ELF
the way MWCC lays one out: its allocated sections (name, type, flags,
alignment, size), its symbols and the relocations of each section. Section
bytes are zeros unless the test supplies them (pool constants are read from the
original executable at test time), so no game bytes are checked in.
`describe` turns a compiled object into such a description.
"""
import json
import struct
from pathlib import Path

FIXTURES = Path(__file__).resolve().parent / 'fixtures'


def describe(obj):
    """The fixture description of a compiled object (an Elf32)."""
    allocated = [s for s in obj.sections if s['flags'] & 2]
    index = {s['index']: i + 1 for i, s in enumerate(allocated)}
    symbols = list(obj.symbols())
    relocations = {}
    for rela in obj.sections:
        if rela['type'] == 4 and rela['info'] in index:
            entries = relocations.setdefault(obj.sections[rela['info']]['name'], [])
            for offset in range(0, rela['size'], 12):
                where, info, addend = struct.unpack_from('>IIi', obj.contents(rela), offset)
                entries.append([where, info & 255, info >> 8, addend])
    return {
        'sections': [{'name': s['name'], 'type': s['type'], 'flags': s['flags'], 'alignment': s['alignment'],
                      'size': s['size']} for s in allocated],
        'symbols': [[s['name'], s['address'], s['size'], s['type'], s['binding'],
                     index.get(s['section'], s['section'] if s['section'] >= 0xFF00 else 0)] for s in symbols[1:]],
        'relocations': relocations,
    }


def build(description, contents=None):
    """A relocatable big-endian PowerPC ELF32 from a description; `contents` maps section names to bytes."""
    contents = contents or {}
    sections = description['sections']
    names = bytearray(b'\0')

    def name(text):
        names.extend(text.encode() + b'\0')
        return len(names) - len(text) - 1

    symbols = [[0, 0, 0, 0, 0, 0]] + description['symbols']
    strings = bytearray(b'\0')
    table = bytearray(16)
    first_global = len(symbols)
    for i, (text, value, size, kind, binding, section) in enumerate(symbols[1:], 1):
        offset = len(strings) if text else 0
        if text:
            strings += text.encode() + b'\0'
        table += struct.pack('>IIIBBH', offset, value, size, binding << 4 | kind, 0, section)
        if binding and first_global == len(symbols):
            first_global = i
    # Section headers: null, the allocated sections, their .rela sections, .symtab, .strtab, .shstrtab.
    headers, blobs = [[0] * 10], []
    for section in sections:
        data = contents.get(section['name'], bytes(section['size'])) if section['type'] != 8 else b''
        headers.append([name(section['name']), section['type'], section['flags'], 0, 0, section['size'], 0, 0,
                        section['alignment'], 0])
        blobs.append(data)
    symtab = len(headers) + len(description['relocations'])
    for target, entries in description['relocations'].items():
        info = next(i for i, s in enumerate(sections, 1) if s['name'] == target)
        data = b''.join(struct.pack('>IIi', where, symbol << 8 | kind, addend) for where, kind, symbol, addend in entries)
        headers.append([name('.rela' + target), 4, 0, 0, 0, len(data), symtab, info, 4, 12])
        blobs.append(data)
    headers.append([name('.symtab'), 2, 0, 0, 0, len(table), symtab + 1, first_global, 4, 16])
    blobs.append(bytes(table))
    headers.append([name('.strtab'), 3, 0, 0, 0, len(strings), 0, 0, 1, 0])
    blobs.append(bytes(strings))
    headers.append([name('.shstrtab'), 3, 0, 0, 0, 0, 0, 0, 1, 0])
    blobs.append(b'')
    headers[-1][5] = len(names)
    blobs[-1] = bytes(names)
    out = bytearray(52)
    for header, data in zip(headers[1:], blobs):
        out += bytes(-len(out) % 8)
        header[4] = len(out)
        out += data
    out += bytes(-len(out) % 4)
    shoff = len(out)
    for header in headers:
        out += struct.pack('>10I', *header)
    out[:16] = b'\x7fELF\x01\x02\x01' + bytes(9)
    struct.pack_into('>HHIIIIIHHHHHH', out, 16, 1, 20, 1, 0, 0, shoff, 0, 52, 0, 0, 40, len(headers),
                     len(headers) - 1)
    return bytes(out)


def load(name):
    """(unit manifest, object description) of a fixture."""
    return (json.loads((FIXTURES / f'{name}.json').read_text()),
            json.loads((FIXTURES / f'{name}.object.json').read_text()))
