"""INTRO.DAT LZSS: jelzőbájt (LSB először, 1 = nyers bájt, 0 = 2 bájtos hivatkozás), gyűrűpuffer N=4096, hivatkozás: pos = b0 | ((b1 & 0xf0) << 4), hossz = (b1 & 0x0f) + 3 (Okumura). Kezdeti puffer: init, írás a 4078-tól."""
import sys, struct
sys.path.insert(0, '.')
from introdat import parse
def unpack(src, outlen, init=0x20, rpos=4078, thr=3, N=4096):
    buf = bytearray([init]) * N; r = rpos; out = bytearray(); i = 0; flags = 0
    while len(out) < outlen and i < len(src):
        flags >>= 1
        if not (flags & 0x100):
            flags = src[i] | 0xff00; i += 1
        if flags & 1:
            if i >= len(src): break
            c = src[i]; i += 1; out.append(c); buf[r] = c; r = (r + 1) & (N - 1)
        else:
            if i + 1 >= len(src): break
            b0, b1 = src[i], src[i + 1]; i += 2
            pos = b0 | ((b1 & 0xf0) << 4); ln = (b1 & 0x0f) + thr
            for k in range(ln):
                c = buf[(pos + k) & (N - 1)]; out.append(c); buf[r] = c; r = (r + 1) & (N - 1)
    return bytes(out[:outlen]), i
if __name__ == '__main__':
    d = open(sys.argv[1], 'rb').read(); es = parse(d)
    for e in es:
        if e["raw"]: continue
        src = d[e['off']:e['off'] + e['pack']]
        for init in (0, 0x20):
            out, used = unpack(src, e['unp'], init)
            print(e['name'], 'init', hex(init), 'out', len(out), '/', e['unp'], 'used', used, '/', e['pack'], out[:24].hex(' '))
        break
