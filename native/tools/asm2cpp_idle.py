# Az 1000:8710..9c0e (üresjárati / 1-es animációs állapot) gépi átírása C++-ra (native/src/idle8710.inc).
# Használat: py asm2cpp_idle.py <seg1000.asm> <kimenet>
import re, sys
src, dst = sys.argv[1], sys.argv[2]
lines = []
for l in open(src, encoding='utf-8', errors='replace'):
    m = re.match(r'^([0-9a-f]{4})  (.*)$', l.rstrip('\n'))
    if not m: continue
    a = int(m.group(1), 16)
    if 0x8710 <= a < 0x9c0f: lines.append((a, m.group(2).strip()))
targets = set()
for a, ins in lines:
    m = re.match(r'^j\w+ 0x([0-9a-f]+)$', ins)
    if m: targets.add(int(m.group(1), 16))
addrs = {a for a, _ in lines}
bad = [hex(t) for t in targets if t not in addrs]
if bad: sys.exit('kulso ugras: ' + ','.join(bad))
MEM = r'word ptr \[0x([0-9a-f]+)\]'
def mem(h): return 'IR(0x%s)' % h
def imm(s): return str(int(s, 16)) if s.startswith('0x') else s
out = ['// GENERÁLT (native/tools/asm2cpp_idle.py) az 1000:8710..9c0e rutinból - ne szerkeszd kézzel.',
       '// ax/cx/dx 16 bites regiszterek; cmp -> (ca, cb), a feltételes ugrás ebből dönt; IR/IW(cím) a DS-változók.',
       'void idle8710() {', '    uint16_t ax = 0, cx = 0, dx = 0, ca = 0, cb = 0; uint8_t al = 0; (void)al;']
for a, ins in lines:
    lab = '  L_%04x: ' % a if a in targets else '    '
    s = None
    if ins == 'ret': s = 'return;'
    elif ins == 'xor dx, dx': s = 'dx = 0;'
    elif ins == 'div cx': s = '{ uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }'
    elif ins == 'mov ax, dx': s = 'ax = dx;'
    elif ins == 'sub dx, ax': s = 'dx = (uint16_t)(dx - ax);'
    elif ins == 'shr ax, cl': s = 'ax = (uint16_t)(ax >> (cx & 0xff));'
    elif ins == 'cmp al, 0': s = 'ca = al; cb = 0;'
    else:
        m = re.match(r'^mov %s, (0x[0-9a-f]+|\d+)$' % MEM, ins)
        if m: s = 'IW(0x%s, %s);' % (m.group(1), imm(m.group(2)))
        m2 = re.match(r'^mov %s, (ax|dx)$' % MEM, ins)
        if m2: s = 'IW(0x%s, %s);' % (m2.group(1), m2.group(2))
        m3 = re.match(r'^mov (ax|cx|dx), %s$' % MEM, ins)
        if m3: s = '%s = %s;' % (m3.group(1), mem(m3.group(2)))
        m4 = re.match(r'^mov (ax|cx|dx), (0x[0-9a-f]+|\d+)$', ins)
        if m4: s = '%s = %s;' % (m4.group(1), imm(m4.group(2)))
        m5 = re.match(r'^mov cl, (\d+)$', ins)
        if m5: s = 'cx = (uint16_t)((cx & 0xff00) | %s);' % m5.group(1)
        m6 = re.match(r'^cmp (ax|dx), (0x[0-9a-f]+|\d+)$', ins)
        if m6: s = 'ca = %s; cb = %s;' % (m6.group(1), imm(m6.group(2)))
        m7 = re.match(r'^cmp %s, (0x[0-9a-f]+|\d+|ax)$' % MEM, ins)
        if m7: s = 'ca = %s; cb = %s;' % (mem(m7.group(1)), imm(m7.group(2)) if m7.group(2) != 'ax' else 'ax')
        m8 = re.match(r'^test ax, (\d+)$', ins)
        if m8: s = 'ca = (uint16_t)(ax & %s); cb = 0;' % m8.group(1)
        m9 = re.match(r'^(add|sub) (ax|dx), (0x[0-9a-f]+|\d+)$', ins)
        if m9: s = '%s = (uint16_t)(%s %s %s);' % (m9.group(2), m9.group(2), '+' if m9.group(1) == 'add' else '-', imm(m9.group(3)))
        m10 = re.match(r'^add ax, %s$' % MEM, ins)
        if m10: s = 'ax = (uint16_t)(ax + %s);' % mem(m10.group(1))
        m11 = re.match(r'^shr (ax|dx), (\d+)$', ins)
        if m11: s = '%s = (uint16_t)(%s >> %s);' % (m11.group(1), m11.group(1), m11.group(2))
        m12 = re.match(r'^(inc|dec) %s$' % MEM, ins)
        if m12: s = 'IW(0x%s, (uint16_t)(%s %s 1));' % (m12.group(2), mem(m12.group(2)), '+' if m12.group(1) == 'inc' else '-')
        m13 = re.match(r'^(add|sub|and) %s, (0x[0-9a-f]+|\d+)$' % MEM, ins)
        if m13: s = 'IW(0x%s, (uint16_t)(%s %s %s));' % (m13.group(2), mem(m13.group(2)), {'add': '+', 'sub': '-', 'and': '&'}[m13.group(1)], imm(m13.group(3)))
        m14 = re.match(r'^call 0x([0-9a-f]+)$', ins)
        if m14:
            t = m14.group(1)[-4:]
            s = {'8318': 'pose8318();', 'f78e': 'al = idleF(IR(0x21ef), IR(0x21f1));', 'd25e': 'ax = (uint16_t)d25e((int16_t)ax);'}.get(t)
        m15 = re.match(r'^(j\w+) 0x([0-9a-f]+)$', ins)
        if m15:
            j, t = m15.group(1), 'goto L_%04x;' % int(m15.group(2), 16)
            cond = {'jmp': None, 'je': 'ca == cb', 'jne': 'ca != cb', 'ja': 'ca > cb', 'jae': 'ca >= cb', 'jb': 'ca < cb', 'jbe': 'ca <= cb',
                    'jg': '(int16_t)ca > (int16_t)cb', 'jge': '(int16_t)ca >= (int16_t)cb', 'jl': '(int16_t)ca < (int16_t)cb', 'jle': '(int16_t)ca <= (int16_t)cb'}[j]
            s = t if cond is None else 'if (%s) %s' % (cond, t)
    if s is None: sys.exit('ismeretlen: %04x %s' % (a, ins))
    out.append('%s%s   // %04x %s' % (lab, s, a, ins))
out.append('}')
open(dst, 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')
print(len(lines), 'utasitas,', len(targets), 'cimke')
