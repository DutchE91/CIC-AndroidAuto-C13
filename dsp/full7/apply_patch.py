#!/usr/bin/env python3
"""Strict unified-diff applier (git diff format, -p1). Every hunk's context must match exactly
(at its line number + running offset, or uniquely elsewhere). Usage: py -3 -I apply_patch.py <patch> <root> [--check]"""
import re, sys
from pathlib import Path

patch, root = Path(sys.argv[1]), Path(sys.argv[2])
check = '--check' in sys.argv
lines = patch.read_bytes().decode('utf-8').split('\n')
files, i = [], 0
while i < len(lines):
    l = lines[i]
    if l.startswith('--- ') and i + 1 < len(lines) and lines[i + 1].startswith('+++ '):
        old = l[4:].split('\t')[0].strip(); new = lines[i + 1][4:].split('\t')[0].strip(); i += 2
        hunks = []
        while i < len(lines) and lines[i].startswith('@@'):
            m = re.match(r'@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@', lines[i]); i += 1
            ol = 1 if m[2] is None else int(m[2]); nl = 1 if m[4] is None else int(m[4])
            body, o, n = [], 0, 0
            while o < ol or n < nl:
                b = lines[i]; i += 1
                if b.startswith('\\'):
                    continue
                t, s = (b[0], b[1:]) if b else (' ', '')
                body.append((t, s))
                o += t in ' -'; n += t in ' +'
            while i < len(lines) and lines[i].startswith('\\'):
                i += 1
            hunks.append((int(m[1]), body))
        files.append((old, new, hunks))
    else:
        i += 1

strip = lambda p: None if p == '/dev/null' else p.split('/', 1)[1]
out = {}
for old, new, hunks in files:
    op, np_ = strip(old), strip(new)
    if op is None:
        src, crlf, final_nl = [], False, True
    else:
        raw = (root / op).read_bytes().decode('utf-8')
        crlf = '\r\n' in raw
        final_nl = raw.endswith('\n')
        src = raw.replace('\r\n', '\n').split('\n')
        if final_nl:
            src.pop()
    off = 0
    for start, body in hunks:
        before = [s for t, s in body if t in ' -']
        after = [s for t, s in body if t in ' +']
        pos = (start - 1 if before else start) + off
        if src[pos:pos + len(before)] != before:
            cands = [k for k in range(len(src) + 1) if src[k:k + len(before)] == before]
            if len(cands) != 1:
                sys.exit(f'FAIL {np_ or op}: hunk @{start} does not apply ({len(cands)} matches)')
            off += cands[0] - pos; pos = cands[0]
        src[pos:pos + len(before)] = after
        off += len(after) - len(before)
    print(f'ok {np_ or op} ({len(hunks)} hunks){" [new]" if op is None else ""}{" [delete]" if np_ is None else ""}')
    nlc = '\r\n' if crlf else '\n'
    out[np_ or op] = None if np_ is None else nlc.join(src) + (nlc if final_nl else '')
if check:
    sys.exit(0)
for p, txt in out.items():
    f = root / p
    if txt is None:
        f.unlink(); continue
    f.parent.mkdir(parents=True, exist_ok=True)
    f.write_bytes(txt.encode('utf-8'))
print('applied', len(out), 'files')
