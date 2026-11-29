"""LZEXE 0.91 kibontó (az INTRO.EXE-hez): a bemenet a 0x20 fejléc utáni adat; 16 bites jelzőszavak (LSB először):
1 = nyers bájt; 00 + 2 bit hossz-2 + 1 bájt távolság (0xff00 | b); 01 + szó: távolság = 0xe000 | (szó >> 3), hossz = (szó & 7) + 2, ha 0: a következő bájt = hossz (0 = vége, 1 = folytatás)."""
import sys, struct
def unpack(d, start):
    out = bytearray(); i = start; bits = d[i] | (d[i + 1] << 8); i += 2; cnt = 16
    def getbit():   # a stub szerint a következő szó BETÖLTÉSE azonnal a 16. bit kivétele után történik (még a hozzá tartozó adatbájt előtt)
        nonlocal bits, cnt, i
        b = bits & 1; bits >>= 1; cnt -= 1
        if cnt == 0: bits = d[i] | (d[i + 1] << 8); i += 2; cnt = 16
        return b
    while True:
        if getbit(): out.append(d[i]); i += 1; continue
        if not getbit():
            ln = (getbit() << 1) | getbit(); ln += 2; span = (d[i] | 0xff00) - 0x10000; i += 1
        else:
            w = d[i] | (d[i + 1] << 8); i += 2
            hi = ((w >> 8) >> 3) | 0xe0; span = ((hi << 8) | (w & 0xff)) - 0x10000; ln = (w >> 8) & 7
            if ln == 0:
                ln = d[i]; i += 1
                if ln == 0: break
                if ln == 1: continue
                ln += 1
            else: ln += 2
        for _ in range(ln): out.append(out[len(out) + span])
    return bytes(out), i
if __name__ == '__main__':
    d = open(sys.argv[1], 'rb').read(); out, used = unpack(d, 0x20)
    print('kibontva', len(out), 'bajt; bemenet', used, '/', len(d))
    open(sys.argv[2], 'wb').write(out)
