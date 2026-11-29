"""Entitás-pozíciók összevetése: emu probe38 napló(k) vs. natív demó-napló (E sorok). Entitásonként az első eltérő kocka.
Használat: py entcmp.py <natív napló> <probe38 napló> [további probe38 naplók]"""
import sys, re
nat = {}
for ln in open(sys.argv[1], encoding='latin1'):
    if ln.startswith('E'):
        p = ln.split(); f = int(p[0][1:]); d = {}
        for i in range(1, len(p), 2):
            gone = p[i + 1].endswith('x'); x, y = p[i + 1].rstrip('x').split(','); d[p[i]] = (int(x), int(y), gone)
        nat[f] = d
ori = {}
for fn in sys.argv[2:]:
    for ln in open(fn, encoding='latin1'):
        m = re.match(r'(\d+) P ', ln)
        if not m: continue
        f = int(m.group(1)); d = {}
        for part in ln.split('|')[1:]:
            q = part.split(); d[q[0]] = (int(q[2].split(',')[0]), int(q[2].split(',')[1]), q[1] != 'st1')
        ori[f] = d
first = {}
for f in sorted(ori):
    if f not in nat: continue
    for k in set(ori[f]) | set(nat[f]):
        o = ori[f].get(k, (None, None, True)); n = nat[f].get(k, (None, None, True))
        if (o[2] and n[2]): continue
        if o != n and k not in first: first[k] = (f, o, n)
for k in sorted(first): print(k, 'elso elteres kocka', first[k][0], 'O', first[k][1], 'N', first[k][2])
