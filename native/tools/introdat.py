"""INTRO.DAT tároló beolvasása. Rekord: [1 bájt előtag] név (12 bájtos mező, az utolsó NUL felülírhatja a 'v' jelzőt) jelző(v / 0) u32 kibontott méret u32 tömörített méret adat.
Az első rekordnál az előtag 2 bájt (34 00). Használat: py introdat.py <INTRO.DAT> [kimeneti mappa]  (nyers bejegyzések: a tömörítettek még tömörítve)"""
import struct, re, sys, os
NAME = re.compile(rb'[A-Z0-9_]{1,8}\.[A-Z]{3}')
def parse(d):
    ents = []; pos = 2
    while pos < len(d) - 10:
        m = NAME.match(d, pos)
        if not m: break
        q = pos + 12; ok = None
        for hdr in (1, 2, 3):
            ul, pl = struct.unpack_from('<II', d, q + hdr)
            ds = q + hdr + 8 + 1; nx = ds + pl
            if ds + pl <= len(d) and (nx >= len(d) or NAME.match(d, nx)): ok = (hdr, ul, pl, ds); break
        if not ok: print('nem illeszkedik:', hex(pos), m.group()); break
        hdr, ul, pl, ds = ok
        ents.append(dict(name=m.group().decode(), unp=ul, pack=pl, off=ds, raw=ul == pl, method=d[ds - 1]))
        pos = ds + pl
    return ents
if __name__ == '__main__':
    d = open(sys.argv[1], 'rb').read(); es = parse(d)
    for e in es: print('%-14s unp %7d pack %7d @%#x %s %s %d' % (e['name'], e['unp'], e['pack'], e['off'], 'raw' if e['raw'] else 'tömörített', 'mód', e['method']))
    print(len(es), 'bejegyzés; vége', hex(es[-1]['off'] + es[-1]['pack']), '/', hex(len(d)))
    if len(sys.argv) > 2:
        os.makedirs(sys.argv[2], exist_ok=True)
        for e in es: open(os.path.join(sys.argv[2], e['name'] + ('' if e['raw'] else '.packed')), 'wb').write(d[e['off']:e['off'] + e['pack']])
