"""Entitás-funkciók felmérése az összes pályán (DAT/DATAnn.BIN): melyik rekord-/alrekord-mező hány pályán nem alapértelmezett.
Használat: py entsurvey.py <játékmappa>"""
import sys, struct, os, collections
G = sys.argv[1]
def unrle(d):
    out = bytearray(); i = 4
    while i + 2 <= len(d):
        n = struct.unpack_from('<H', d, i)[0]; i += 2
        if n == 0: break
        if n > 32000: out += bytes([d[i]]) * (n - 32000); i += 1
        else: out += d[i:i + n]; i += n
    return out
def w(b, o): return struct.unpack_from('<h', b, o)[0]
cnt = collections.defaultdict(set)
for n in range(1, 200):
    fn = os.path.join(G, 'DAT', 'DATA%02d.BIN' % n)
    if not os.path.exists(fn): continue
    d = unrle(open(fn, 'rb').read())
    if len(d) < 25400: continue
    for i in range(10):
        r = d[8318 + i * 0x698: 8318 + (i + 1) * 0x698]
        if w(r, 0x6c + 0x4a) <= 0: continue
        if w(r, 0xc) == 0: cnt["inaktiv indulas"].add(n)
        cnt['type%d' % r[0]].add(n)
        if w(r, 4): cnt['rec+4 (villanas)'].add(n)
        if r[0x68]: cnt['rec+68 (lo)'].add(n)
        if w(r, 0xa): cnt['rec+a (jutalom)'].add(n)
        if w(r, 0xc) != 1: cnt['allapot%d' % w(r, 0xc)].add(n)
        for o, nm in ((0x10, 'akt jatekos be'), (0x18, 'akt jatekos ki'), (0x22, 'akt ent be'), (0x2c, 'akt ent ki')):
            if w(r, o) != -1: cnt[nm].add(n)
        for k in range(10):
            s = r[0x6c + k * 0x9e: 0x6c + (k + 1) * 0x9e]
            if w(s, 0x46) <= 0 and w(s, 0x4a) <= 0: break
            cnt['mt%d' % s[8]].add(n)
            if s[0xa]: cnt['szilard(sub+a)'].add(n)
            if s[0xb]: cnt['szel kapcsolo(sub+b)'].add(n)
            if w(s, 0xc) != -1: cnt['masik ent aktivalasa(sub+c)'].add(n)
            if s[0x36]: cnt['eltunes(sub+36)'].add(n)
            if s[0x39] or s[0x3b]: cnt['vizszint(sub+38..3b)'].add(n)
            if w(s, 0x3c) != -1: cnt['lovespont(sub+3c)'].add(n)
            if w(s, 0x40) != -1: cnt['viz-cel(sub+40)'].add(n)
            if s[0x46 + 0x54]: cnt['szamlalo(sub+9a)'].add(n)
            if w(s, 0x46 + 0x50): cnt['anim(sub+96)'].add(n)
            for o, nm in ((0x10, 'sub jatekos be'), (0x1a, 'sub jatekos ki'), (0x24, 'sub ent be'), (0x2e, 'sub ent ki')):
                if w(s, o) != -1: cnt[nm].add(n)
for k in sorted(cnt): print('%-28s %3d  %s' % (k, len(cnt[k]), sorted(cnt[k])[:12]))
