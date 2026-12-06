#!/usr/bin/env python3
"""leguard.py SRC...: wrap the body of each byte-shuffling ChangeEndian definition in
#ifndef GAME_LITTLE_ENDIAN / #endif (the PC, a little-endian host, skips the game's swaps).
Delegating one-liners and already guarded bodies are left alone. Prints what it changed."""
import re, sys
for path in sys.argv[1:]:
    lines = open(path).read().split('\n')
    out, i, n = [], 0, 0
    while i < len(lines):
        l = lines[i]
        out.append(l)
        if re.match(r'^(static |template <class T> )?(static )?inline void ChangeEndian\([^)]*\) \{\s*$', l):
            j, depth = i + 1, 1
            while True:
                depth += lines[j].count('{') - lines[j].count('}')
                if depth == 0:
                    break
                j += 1
            body = lines[i + 1:j]
            text = '\n'.join(body)
            if 'GAME_LITTLE_ENDIAN' not in text and re.search(r'bytes|unsigned char|<<|>>|__', text):
                out.append('#ifndef GAME_LITTLE_ENDIAN')
                out.extend(body)
                out.append('#endif')
                out.append(lines[j])
                n += 1
                i = j + 1
                continue
        i += 1
    open(path, 'w').write('\n'.join(out))
    print(path, n)
