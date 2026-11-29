"""INTRO .LMH / .LMO filmek: képkocka-típus (1. bájt): 0 = nyers, 0x10 = LZSS (teljes kép), 1 = különbség (lásd apply_delta), 2 = ugyanaz. u16 = méret."""
import struct, sys
sys.path.insert(0, '.')
from intro_lz import unpack
def load(base, n):
    lmo = open('%s/%s.LMO' % (base, n), 'rb').read(); lmh = open('%s/%s.LMH' % (base, n), 'rb').read()
    c, w, h, _ = struct.unpack_from('<4H', lmh, 0)
    offs = [0] + list(struct.unpack_from('<%dI' % (c - 1), lmh, 10)) + [len(lmo)]
    return lmo, c, w, h, offs
def apply_delta(prev, p, total):
    """A különbség-kép dekódolója az INTRO.EXE eredeti rutinjából (kibontott kép 0x153a0..): op = b0, n = b0 & 0x3f;
    ha az előző op 01-es típusú volt (jelző): ez a bájt KIHAGYÁS n; különben b0 & 0x80: kihagyás n (a 10 és 11 előtag egyaránt);
    b0 & 0x40: EGY képpont = n + (b1 & 0xc0) (b1 = a következő bájt, nem fogy el), jelző = 1 (a következő bájt kihagyás);
    egyébként (00): n nyers képpont."""
    cur = bytearray(prev); pos = 0; i = 0; flag = 0
    while pos < total and i < len(p):
        b0 = p[i]; b1 = p[i + 1] if i + 1 < len(p) else 0; n = b0 & 0x3f; i += 1
        if flag: flag = 0; pos += n
        elif b0 & 0x80: pos += n
        elif b0 & 0x40: cur[pos] = n + (b1 & 0xc0); pos += 1; flag = 1
        else: cur[pos:pos + n] = p[i:i + n]; i += n; pos += n
    return bytes(cur), (i, len(p), pos, total)
if __name__ == '__main__':
    base, name = sys.argv[1], sys.argv[2]
    lmo, c, w, h, offs = load(base, name); total = w * h
    prev = None
    for k in range(c):
        f = lmo[offs[k]:offs[k + 1]]; t = f[0]; sz = struct.unpack_from('<H', f, 1)[0] if len(f) >= 3 else 0
        if t == 0x10: cur = unpack(f[3:], total, 0, 4078, 3)[0]; info = 'LZ'
        elif t == 0: cur = f[3:3 + total]; info = 'raw'
        elif t == 2: cur = prev; info = 'same'
        elif t == 1: cur, info = apply_delta(prev, f[3:], total)
        else: cur = None; info = 'ismeretlen tipus %d' % t
        print(k, 'type', t, 'len', len(f), 'hdr size', sz, info)
        prev = cur
