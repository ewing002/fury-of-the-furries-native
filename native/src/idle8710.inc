// GENERÁLT (native/tools/asm2cpp_idle.py) az 1000:8710..9c0e rutinból - ne szerkeszd kézzel.
// ax/cx/dx 16 bites regiszterek; cmp -> (ca, cb), a feltételes ugrás ebből dönt; IR/IW(cím) a DS-változók.
void idle8710() {
    uint16_t ax = 0, cx = 0, dx = 0, ca = 0, cb = 0; uint8_t al = 0; (void)al;
    ca = IR(0x2060); cb = 0;   // 8710 cmp word ptr [0x2060], 0
    if (ca != cb) goto L_8743;   // 8715 jne 0x8743
    ca = IR(0x2062); cb = 0;   // 8717 cmp word ptr [0x2062], 0
    if (ca != cb) goto L_8743;   // 871c jne 0x8743
    cx = (uint16_t)((cx & 0xff00) | 5);   // 871e mov cl, 5
    ax = IR(0x2070);   // 8720 mov ax, word ptr [0x2070]
    ax = (uint16_t)(ax >> (cx & 0xff));   // 8723 shr ax, cl
    IW(0x21ef, ax);   // 8725 mov word ptr [0x21ef], ax
    ax = IR(0x2072);   // 8728 mov ax, word ptr [0x2072]
    ax = (uint16_t)(ax >> (cx & 0xff));   // 872b shr ax, cl
    ax = (uint16_t)(ax + 8);   // 872d add ax, 8
    IW(0x21f1, ax);   // 8730 mov word ptr [0x21f1], ax
    al = idleF(IR(0x21ef), IR(0x21f1));   // 8733 call 0xf78e
    ca = al; cb = 0;   // 8736 cmp al, 0
    if (ca == cb) goto L_8743;   // 8738 je 0x8743
    ca = IR(0x26e8); cb = 1;   // 873a cmp word ptr [0x26e8], 1
    if (ca == cb) goto L_8743;   // 873f je 0x8743
    goto L_875c;   // 8741 jmp 0x875c
  L_8743: IW(0x513d, 0);   // 8743 mov word ptr [0x513d], 0
    IW(0x2094, 0);   // 8749 mov word ptr [0x2094], 0
    IW(0x2098, 0);   // 874f mov word ptr [0x2098], 0
    IW(0x2096, 0);   // 8755 mov word ptr [0x2096], 0
    return;   // 875b ret
  L_875c: IW(0x2098, (uint16_t)(IR(0x2098) + 1));   // 875c inc word ptr [0x2098]
    ca = IR(0x2098); cb = 60;   // 8760 cmp word ptr [0x2098], 0x3c
    if ((int16_t)ca >= (int16_t)cb) goto L_87e3;   // 8765 jge 0x87e3
    IW(0x2096, 0);   // 8767 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 876d mov word ptr [0x2190], 0x191b
    pose8318();   // 8773 call 0x8318
    ax = IR(0x18a3);   // 8776 mov ax, word ptr [0x18a3]
    ax = (uint16_t)(ax + IR(0x189d));   // 8779 add ax, word ptr [0x189d]
    ax = (uint16_t)d25e((int16_t)ax);   // 877d call 0xd25e
    ax = (uint16_t)(ax + IR(0x2070));   // 8780 add ax, word ptr [0x2070]
    ax = (uint16_t)(ax + IR(0x18a3));   // 8784 add ax, word ptr [0x18a3]
    ax = (uint16_t)d25e((int16_t)ax);   // 8788 call 0xd25e
    ax = (uint16_t)(ax + IR(0x2072));   // 878b add ax, word ptr [0x2072]
    ax = (uint16_t)(ax + IR(0x189d));   // 878f add ax, word ptr [0x189d]
    IW(0x189d, ax);   // 8793 mov word ptr [0x189d], ax
    dx = 0;   // 8796 xor dx, dx
    cx = 9;   // 8798 mov cx, 9
    ca = IR(0x558d); cb = 1;   // 879b cmp word ptr [0x558d], 1
    if (ca != cb) goto L_87a5;   // 87a0 jne 0x87a5
    cx = 9;   // 87a2 mov cx, 9
  L_87a5: ca = IR(0x558d); cb = 3;   // 87a5 cmp word ptr [0x558d], 3
    if (ca != cb) goto L_87af;   // 87aa jne 0x87af
    cx = 10;   // 87ac mov cx, 0xa
  L_87af: ca = IR(0x558d); cb = 4;   // 87af cmp word ptr [0x558d], 4
    if (ca != cb) goto L_87b9;   // 87b4 jne 0x87b9
    cx = 9;   // 87b6 mov cx, 9
  L_87b9: { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 87b9 div cx
    IW(0x18a3, dx);   // 87bb mov word ptr [0x18a3], dx
    ca = IR(0x558d); cb = 4;   // 87bf cmp word ptr [0x558d], 4
    if (ca != cb) goto L_87e2;   // 87c4 jne 0x87e2
    ca = IR(0x1899); cb = 1;   // 87c6 cmp word ptr [0x1899], 1
    if (ca != cb) goto L_87d5;   // 87cb jne 0x87d5
    IW(0x18a3, 3);   // 87cd mov word ptr [0x18a3], 3
    goto L_87e2;   // 87d3 jmp 0x87e2
  L_87d5: ca = IR(0x189b); cb = 1;   // 87d5 cmp word ptr [0x189b], 1
    if (ca != cb) goto L_87e2;   // 87da jne 0x87e2
    IW(0x18a3, 8);   // 87dc mov word ptr [0x18a3], 8
  L_87e2: return;   // 87e2 ret
  L_87e3: ca = IR(0x189f); cb = 0;   // 87e3 cmp word ptr [0x189f], 0
    if (ca == cb) goto L_87f0;   // 87e8 je 0x87f0
    IW(0x18a3, 3);   // 87ea mov word ptr [0x18a3], 3
  L_87f0: ca = IR(0x18a1); cb = 0;   // 87f0 cmp word ptr [0x18a1], 0
    if (ca == cb) goto L_87fc;   // 87f5 je 0x87fc
    IW(0x18a3, (uint16_t)(IR(0x18a3) & 1));   // 87f7 and word ptr [0x18a3], 1
  L_87fc: ca = IR(0x558d); cb = 3;   // 87fc cmp word ptr [0x558d], 3
    if (ca == cb) goto L_8806;   // 8801 je 0x8806
    goto L_8ce2;   // 8803 jmp 0x8ce2
  L_8806: ax = IR(0x2098);   // 8806 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 8809 sub ax, 0x3c
    ca = IR(0x18a3); cb = 0;   // 880c cmp word ptr [0x18a3], 0
    if (ca != cb) goto L_883d;   // 8811 jne 0x883d
  L_8813: ax = (uint16_t)(ax >> 1);   // 8813 shr ax, 1
    ca = ax; cb = 6;   // 8815 cmp ax, 6
    if (ca != cb) goto L_8830;   // 8818 jne 0x8830
    IW(0x2096, 0);   // 881a mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 8820 mov word ptr [0x2190], 0x191b
    pose8318();   // 8826 call 0x8318
    IW(0x2098, 0);   // 8829 mov word ptr [0x2098], 0
    return;   // 882f ret
  L_8830: IW(0x2190, 16652);   // 8830 mov word ptr [0x2190], 0x410c
    IW(0x2096, ax);   // 8836 mov word ptr [0x2096], ax
    pose8318();   // 8839 call 0x8318
    return;   // 883c ret
  L_883d: ca = IR(0x18a3); cb = 1;   // 883d cmp word ptr [0x18a3], 1
    if (ca != cb) goto L_8892;   // 8842 jne 0x8892
    ca = IR(0xb805); cb = 1;   // 8844 cmp word ptr [0xb805], 1
    if (ca != cb) goto L_8813;   // 8849 jne 0x8813
    dx = 0;   // 884b xor dx, dx
    cx = 3;   // 884d mov cx, 3
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 8850 div cx
    dx = 0;   // 8852 xor dx, dx
    cx = 6;   // 8854 mov cx, 6
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 8857 div cx
    ca = ax; cb = 10;   // 8859 cmp ax, 0xa
    if (ca != cb) goto L_8874;   // 885c jne 0x8874
    IW(0x2096, 0);   // 885e mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 8864 mov word ptr [0x2190], 0x191b
    pose8318();   // 886a call 0x8318
    IW(0x2098, 0);   // 886d mov word ptr [0x2098], 0
    return;   // 8873 ret
  L_8874: IW(0x2190, 15393);   // 8874 mov word ptr [0x2190], 0x3c21
    IW(0x2096, dx);   // 887a mov word ptr [0x2096], dx
    ca = dx; cb = 2;   // 887e cmp dx, 2
    if (ca < cb) goto L_888e;   // 8881 jb 0x888e
    IW(0x2190, 16640);   // 8883 mov word ptr [0x2190], 0x4100
    IW(0x2096, (uint16_t)(IR(0x2096) - 2));   // 8889 sub word ptr [0x2096], 2
  L_888e: pose8318();   // 888e call 0x8318
    return;   // 8891 ret
  L_8892: ca = IR(0x18a3); cb = 2;   // 8892 cmp word ptr [0x18a3], 2
    if (ca != cb) goto L_88de;   // 8897 jne 0x88de
    ca = ax; cb = 30;   // 8899 cmp ax, 0x1e
    if (ca > cb) goto L_88c8;   // 889c ja 0x88c8
    ca = ax; cb = 5;   // 889e cmp ax, 5
    if (ca < cb) goto L_88b8;   // 88a1 jb 0x88b8
    ca = ax; cb = 25;   // 88a3 cmp ax, 0x19
    if (ca > cb) goto L_88b8;   // 88a6 ja 0x88b8
    IW(0x2096, 0);   // 88a8 mov word ptr [0x2096], 0
    IW(0x2190, 16670);   // 88ae mov word ptr [0x2190], 0x411e
    pose8318();   // 88b4 call 0x8318
    return;   // 88b7 ret
  L_88b8: IW(0x2096, 0);   // 88b8 mov word ptr [0x2096], 0
    IW(0x2190, 10288);   // 88be mov word ptr [0x2190], 0x2830
    pose8318();   // 88c4 call 0x8318
    return;   // 88c7 ret
  L_88c8: IW(0x2096, 0);   // 88c8 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 88ce mov word ptr [0x2190], 0x191b
    pose8318();   // 88d4 call 0x8318
    IW(0x2098, 0);   // 88d7 mov word ptr [0x2098], 0
    return;   // 88dd ret
  L_88de: ca = IR(0x18a3); cb = 3;   // 88de cmp word ptr [0x18a3], 3
    if (ca != cb) goto L_892a;   // 88e3 jne 0x892a
    ca = ax; cb = 30;   // 88e5 cmp ax, 0x1e
    if (ca > cb) goto L_8914;   // 88e8 ja 0x8914
    ca = ax; cb = 5;   // 88ea cmp ax, 5
    if (ca < cb) goto L_8904;   // 88ed jb 0x8904
    ca = ax; cb = 25;   // 88ef cmp ax, 0x19
    if (ca > cb) goto L_8904;   // 88f2 ja 0x8904
    IW(0x2096, 0);   // 88f4 mov word ptr [0x2096], 0
    IW(0x2190, 16673);   // 88fa mov word ptr [0x2190], 0x4121
    pose8318();   // 8900 call 0x8318
    return;   // 8903 ret
  L_8904: IW(0x2096, 0);   // 8904 mov word ptr [0x2096], 0
    IW(0x2190, 10291);   // 890a mov word ptr [0x2190], 0x2833
    pose8318();   // 8910 call 0x8318
    return;   // 8913 ret
  L_8914: IW(0x2096, 0);   // 8914 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 891a mov word ptr [0x2190], 0x191b
    pose8318();   // 8920 call 0x8318
    IW(0x2098, 0);   // 8923 mov word ptr [0x2098], 0
    return;   // 8929 ret
  L_892a: ca = IR(0x18a3); cb = 4;   // 892a cmp word ptr [0x18a3], 4
    if (ca == cb) goto L_8934;   // 892f je 0x8934
    goto L_89bd;   // 8931 jmp 0x89bd
  L_8934: ca = ax; cb = 20;   // 8934 cmp ax, 0x14
    if (ca > cb) goto L_8963;   // 8937 ja 0x8963
    ca = ax; cb = 5;   // 8939 cmp ax, 5
    if (ca < cb) goto L_8953;   // 893c jb 0x8953
    ca = ax; cb = 15;   // 893e cmp ax, 0xf
    if (ca > cb) goto L_8953;   // 8941 ja 0x8953
    IW(0x2096, 0);   // 8943 mov word ptr [0x2096], 0
    IW(0x2190, 16670);   // 8949 mov word ptr [0x2190], 0x411e
    pose8318();   // 894f call 0x8318
    return;   // 8952 ret
  L_8953: IW(0x2096, 0);   // 8953 mov word ptr [0x2096], 0
    IW(0x2190, 10288);   // 8959 mov word ptr [0x2190], 0x2830
    pose8318();   // 895f call 0x8318
    return;   // 8962 ret
  L_8963: ca = ax; cb = 30;   // 8963 cmp ax, 0x1e
    if (ca > cb) goto L_8978;   // 8966 ja 0x8978
    IW(0x2096, 0);   // 8968 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 896e mov word ptr [0x2190], 0x191b
    pose8318();   // 8974 call 0x8318
    return;   // 8977 ret
  L_8978: ca = ax; cb = 50;   // 8978 cmp ax, 0x32
    if (ca > cb) goto L_89a7;   // 897b ja 0x89a7
    ca = ax; cb = 35;   // 897d cmp ax, 0x23
    if (ca < cb) goto L_8997;   // 8980 jb 0x8997
    ca = ax; cb = 45;   // 8982 cmp ax, 0x2d
    if (ca > cb) goto L_8997;   // 8985 ja 0x8997
    IW(0x2096, 0);   // 8987 mov word ptr [0x2096], 0
    IW(0x2190, 16673);   // 898d mov word ptr [0x2190], 0x4121
    pose8318();   // 8993 call 0x8318
    return;   // 8996 ret
  L_8997: IW(0x2096, 0);   // 8997 mov word ptr [0x2096], 0
    IW(0x2190, 10291);   // 899d mov word ptr [0x2190], 0x2833
    pose8318();   // 89a3 call 0x8318
    return;   // 89a6 ret
  L_89a7: IW(0x2096, 0);   // 89a7 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 89ad mov word ptr [0x2190], 0x191b
    pose8318();   // 89b3 call 0x8318
    IW(0x2098, 0);   // 89b6 mov word ptr [0x2098], 0
    return;   // 89bc ret
  L_89bd: ca = IR(0x18a3); cb = 5;   // 89bd cmp word ptr [0x18a3], 5
    if (ca != cb) goto L_8a3b;   // 89c2 jne 0x8a3b
    ax = IR(0x2098);   // 89c4 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 89c7 sub ax, 0x3c
    ca = ax; cb = 100;   // 89ca cmp ax, 0x64
    if (ca < cb) goto L_89e5;   // 89cd jb 0x89e5
    IW(0x2096, 0);   // 89cf mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 89d5 mov word ptr [0x2190], 0x191b
    pose8318();   // 89db call 0x8318
    IW(0x2098, 0);   // 89de mov word ptr [0x2098], 0
    return;   // 89e4 ret
  L_89e5: dx = 0;   // 89e5 xor dx, dx
    cx = 16;   // 89e7 mov cx, 0x10
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 89ea div cx
    ca = dx; cb = 4;   // 89ec cmp dx, 4
    if (ca >= cb) goto L_8a01;   // 89ef jae 0x8a01
    IW(0x2096, 0);   // 89f1 mov word ptr [0x2096], 0
    IW(0x2190, 2608);   // 89f7 mov word ptr [0x2190], 0xa30
    pose8318();   // 89fd call 0x8318
    return;   // 8a00 ret
  L_8a01: ca = dx; cb = 8;   // 8a01 cmp dx, 8
    if (ca >= cb) goto L_8a16;   // 8a04 jae 0x8a16
    IW(0x2096, 0);   // 8a06 mov word ptr [0x2096], 0
    IW(0x2190, 2611);   // 8a0c mov word ptr [0x2190], 0xa33
    pose8318();   // 8a12 call 0x8318
    return;   // 8a15 ret
  L_8a16: ca = dx; cb = 12;   // 8a16 cmp dx, 0xc
    if (ca >= cb) goto L_8a2b;   // 8a19 jae 0x8a2b
    IW(0x2096, 0);   // 8a1b mov word ptr [0x2096], 0
    IW(0x2190, 2614);   // 8a21 mov word ptr [0x2190], 0xa36
    pose8318();   // 8a27 call 0x8318
    return;   // 8a2a ret
  L_8a2b: IW(0x2096, 0);   // 8a2b mov word ptr [0x2096], 0
    IW(0x2190, 2611);   // 8a31 mov word ptr [0x2190], 0xa33
    pose8318();   // 8a37 call 0x8318
    return;   // 8a3a ret
  L_8a3b: ca = IR(0x18a3); cb = 6;   // 8a3b cmp word ptr [0x18a3], 6
    if (ca == cb) goto L_8a45;   // 8a40 je 0x8a45
    goto L_8b13;   // 8a42 jmp 0x8b13
  L_8a45: ax = IR(0x2098);   // 8a45 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 8a48 sub ax, 0x3c
    ca = ax; cb = 100;   // 8a4b cmp ax, 0x64
    if (ca < cb) goto L_8a66;   // 8a4e jb 0x8a66
    IW(0x2096, 0);   // 8a50 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 8a56 mov word ptr [0x2190], 0x191b
    pose8318();   // 8a5c call 0x8318
    IW(0x2098, 0);   // 8a5f mov word ptr [0x2098], 0
    return;   // 8a65 ret
  L_8a66: ca = ax; cb = 5;   // 8a66 cmp ax, 5
    if (ca >= cb) goto L_8a7b;   // 8a69 jae 0x8a7b
    IW(0x2096, 0);   // 8a6b mov word ptr [0x2096], 0
    IW(0x2190, 10294);   // 8a71 mov word ptr [0x2190], 0x2836
    pose8318();   // 8a77 call 0x8318
    return;   // 8a7a ret
  L_8a7b: ca = ax; cb = 10;   // 8a7b cmp ax, 0xa
    if (ca >= cb) goto L_8a90;   // 8a7e jae 0x8a90
    IW(0x2096, 0);   // 8a80 mov word ptr [0x2096], 0
    IW(0x2190, 10297);   // 8a86 mov word ptr [0x2190], 0x2839
    pose8318();   // 8a8c call 0x8318
    return;   // 8a8f ret
  L_8a90: ca = ax; cb = 95;   // 8a90 cmp ax, 0x5f
    if (ca <= cb) goto L_8aa5;   // 8a93 jbe 0x8aa5
    IW(0x2096, 0);   // 8a95 mov word ptr [0x2096], 0
    IW(0x2190, 10294);   // 8a9b mov word ptr [0x2190], 0x2836
    pose8318();   // 8aa1 call 0x8318
    return;   // 8aa4 ret
  L_8aa5: ca = ax; cb = 90;   // 8aa5 cmp ax, 0x5a
    if (ca <= cb) goto L_8aba;   // 8aa8 jbe 0x8aba
    IW(0x2096, 0);   // 8aaa mov word ptr [0x2096], 0
    IW(0x2190, 10297);   // 8ab0 mov word ptr [0x2190], 0x2839
    pose8318();   // 8ab6 call 0x8318
    return;   // 8ab9 ret
  L_8aba: ax = (uint16_t)(ax - 10);   // 8aba sub ax, 0xa
    dx = 0;   // 8abd xor dx, dx
    cx = 16;   // 8abf mov cx, 0x10
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 8ac2 div cx
    ca = dx; cb = 4;   // 8ac4 cmp dx, 4
    if (ca >= cb) goto L_8ad9;   // 8ac7 jae 0x8ad9
    IW(0x2096, 0);   // 8ac9 mov word ptr [0x2096], 0
    IW(0x2190, 11559);   // 8acf mov word ptr [0x2190], 0x2d27
    pose8318();   // 8ad5 call 0x8318
    return;   // 8ad8 ret
  L_8ad9: ca = dx; cb = 8;   // 8ad9 cmp dx, 8
    if (ca >= cb) goto L_8aee;   // 8adc jae 0x8aee
    IW(0x2096, 0);   // 8ade mov word ptr [0x2096], 0
    IW(0x2190, 11562);   // 8ae4 mov word ptr [0x2190], 0x2d2a
    pose8318();   // 8aea call 0x8318
    return;   // 8aed ret
  L_8aee: ca = dx; cb = 12;   // 8aee cmp dx, 0xc
    if (ca >= cb) goto L_8b03;   // 8af1 jae 0x8b03
    IW(0x2096, 0);   // 8af3 mov word ptr [0x2096], 0
    IW(0x2190, 11565);   // 8af9 mov word ptr [0x2190], 0x2d2d
    pose8318();   // 8aff call 0x8318
    return;   // 8b02 ret
  L_8b03: IW(0x2096, 0);   // 8b03 mov word ptr [0x2096], 0
    IW(0x2190, 11562);   // 8b09 mov word ptr [0x2190], 0x2d2a
    pose8318();   // 8b0f call 0x8318
    return;   // 8b12 ret
  L_8b13: ca = IR(0x18a3); cb = 7;   // 8b13 cmp word ptr [0x18a3], 7
    if (ca == cb) goto L_8b1d;   // 8b18 je 0x8b1d
    goto L_8c81;   // 8b1a jmp 0x8c81
  L_8b1d: ax = IR(0x2098);   // 8b1d mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 8b20 sub ax, 0x3c
    ca = ax; cb = 165;   // 8b23 cmp ax, 0xa5
    if (ca < cb) goto L_8b3e;   // 8b26 jb 0x8b3e
    IW(0x2096, 0);   // 8b28 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 8b2e mov word ptr [0x2190], 0x191b
    pose8318();   // 8b34 call 0x8318
    IW(0x2098, 0);   // 8b37 mov word ptr [0x2098], 0
    return;   // 8b3d ret
  L_8b3e: ca = ax; cb = 5;   // 8b3e cmp ax, 5
    if (ca >= cb) goto L_8b53;   // 8b41 jae 0x8b53
    IW(0x2096, 0);   // 8b43 mov word ptr [0x2096], 0
    IW(0x2190, 12839);   // 8b49 mov word ptr [0x2190], 0x3227
    pose8318();   // 8b4f call 0x8318
    return;   // 8b52 ret
  L_8b53: ca = ax; cb = 10;   // 8b53 cmp ax, 0xa
    if (ca >= cb) goto L_8b68;   // 8b56 jae 0x8b68
    IW(0x2096, 0);   // 8b58 mov word ptr [0x2096], 0
    IW(0x2190, 12842);   // 8b5e mov word ptr [0x2190], 0x322a
    pose8318();   // 8b64 call 0x8318
    return;   // 8b67 ret
  L_8b68: ca = ax; cb = 15;   // 8b68 cmp ax, 0xf
    if (ca >= cb) goto L_8b7d;   // 8b6b jae 0x8b7d
    IW(0x2096, 0);   // 8b6d mov word ptr [0x2096], 0
    IW(0x2190, 12845);   // 8b73 mov word ptr [0x2190], 0x322d
    pose8318();   // 8b79 call 0x8318
    return;   // 8b7c ret
  L_8b7d: ca = ax; cb = 20;   // 8b7d cmp ax, 0x14
    if (ca >= cb) goto L_8b92;   // 8b80 jae 0x8b92
    IW(0x2096, 0);   // 8b82 mov word ptr [0x2096], 0
    IW(0x2190, 12848);   // 8b88 mov word ptr [0x2190], 0x3230
    pose8318();   // 8b8e call 0x8318
    return;   // 8b91 ret
  L_8b92: ca = ax; cb = 25;   // 8b92 cmp ax, 0x19
    if (ca >= cb) goto L_8ba7;   // 8b95 jae 0x8ba7
    IW(0x2096, 0);   // 8b97 mov word ptr [0x2096], 0
    IW(0x2190, 12845);   // 8b9d mov word ptr [0x2190], 0x322d
    pose8318();   // 8ba3 call 0x8318
    return;   // 8ba6 ret
  L_8ba7: ca = ax; cb = 30;   // 8ba7 cmp ax, 0x1e
    if (ca >= cb) goto L_8bbc;   // 8baa jae 0x8bbc
    IW(0x2096, 0);   // 8bac mov word ptr [0x2096], 0
    IW(0x2190, 12842);   // 8bb2 mov word ptr [0x2190], 0x322a
    pose8318();   // 8bb8 call 0x8318
    return;   // 8bbb ret
  L_8bbc: ca = ax; cb = 160;   // 8bbc cmp ax, 0xa0
    if (ca < cb) goto L_8bc4;   // 8bbf jb 0x8bc4
    goto L_8c71;   // 8bc1 jmp 0x8c71
  L_8bc4: ax = (uint16_t)(ax - 30);   // 8bc4 sub ax, 0x1e
    dx = 0;   // 8bc7 xor dx, dx
    cx = 26;   // 8bc9 mov cx, 0x1a
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 8bcc div cx
    ca = dx; cb = 2;   // 8bce cmp dx, 2
    if (ca >= cb) goto L_8be3;   // 8bd1 jae 0x8be3
    IW(0x2096, 0);   // 8bd3 mov word ptr [0x2096], 0
    IW(0x2190, 12851);   // 8bd9 mov word ptr [0x2190], 0x3233
    pose8318();   // 8bdf call 0x8318
    return;   // 8be2 ret
  L_8be3: ca = dx; cb = 4;   // 8be3 cmp dx, 4
    if (ca >= cb) goto L_8bf8;   // 8be6 jae 0x8bf8
    IW(0x2096, 0);   // 8be8 mov word ptr [0x2096], 0
    IW(0x2190, 12854);   // 8bee mov word ptr [0x2190], 0x3236
    pose8318();   // 8bf4 call 0x8318
    return;   // 8bf7 ret
  L_8bf8: ca = dx; cb = 6;   // 8bf8 cmp dx, 6
    if (ca >= cb) goto L_8c0d;   // 8bfb jae 0x8c0d
    IW(0x2096, 0);   // 8bfd mov word ptr [0x2096], 0
    IW(0x2190, 12857);   // 8c03 mov word ptr [0x2190], 0x3239
    pose8318();   // 8c09 call 0x8318
    return;   // 8c0c ret
  L_8c0d: ca = dx; cb = 8;   // 8c0d cmp dx, 8
    if (ca >= cb) goto L_8c22;   // 8c10 jae 0x8c22
    IW(0x2096, 0);   // 8c12 mov word ptr [0x2096], 0
    IW(0x2190, 16691);   // 8c18 mov word ptr [0x2190], 0x4133
    pose8318();   // 8c1e call 0x8318
    return;   // 8c21 ret
  L_8c22: ca = dx; cb = 10;   // 8c22 cmp dx, 0xa
    if (ca >= cb) goto L_8c37;   // 8c25 jae 0x8c37
    IW(0x2096, 0);   // 8c27 mov word ptr [0x2096], 0
    IW(0x2190, 12857);   // 8c2d mov word ptr [0x2190], 0x3239
    pose8318();   // 8c33 call 0x8318
    return;   // 8c36 ret
  L_8c37: ca = dx; cb = 12;   // 8c37 cmp dx, 0xc
    if (ca >= cb) goto L_8c4c;   // 8c3a jae 0x8c4c
    IW(0x2096, 0);   // 8c3c mov word ptr [0x2096], 0
    IW(0x2190, 12854);   // 8c42 mov word ptr [0x2190], 0x3236
    pose8318();   // 8c48 call 0x8318
    return;   // 8c4b ret
  L_8c4c: ca = dx; cb = 14;   // 8c4c cmp dx, 0xe
    if (ca >= cb) goto L_8c61;   // 8c4f jae 0x8c61
    IW(0x2096, 0);   // 8c51 mov word ptr [0x2096], 0
    IW(0x2190, 12851);   // 8c57 mov word ptr [0x2190], 0x3233
    pose8318();   // 8c5d call 0x8318
    return;   // 8c60 ret
  L_8c61: IW(0x2096, 0);   // 8c61 mov word ptr [0x2096], 0
    IW(0x2190, 12842);   // 8c67 mov word ptr [0x2190], 0x322a
    pose8318();   // 8c6d call 0x8318
    return;   // 8c70 ret
  L_8c71: IW(0x2096, 0);   // 8c71 mov word ptr [0x2096], 0
    IW(0x2190, 12839);   // 8c77 mov word ptr [0x2190], 0x3227
    pose8318();   // 8c7d call 0x8318
    return;   // 8c80 ret
  L_8c81: ax = IR(0x2098);   // 8c81 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 8c84 sub ax, 0x3c
    ca = ax; cb = 60;   // 8c87 cmp ax, 0x3c
    if (ca < cb) goto L_8ca2;   // 8c8a jb 0x8ca2
    IW(0x2096, 0);   // 8c8c mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 8c92 mov word ptr [0x2190], 0x191b
    pose8318();   // 8c98 call 0x8318
    IW(0x2098, 0);   // 8c9b mov word ptr [0x2098], 0
    return;   // 8ca1 ret
  L_8ca2: ca = ax; cb = 20;   // 8ca2 cmp ax, 0x14
    if (ca >= cb) goto L_8cb7;   // 8ca5 jae 0x8cb7
    ax = (uint16_t)(ax >> 2);   // 8ca7 shr ax, 2
    IW(0x2096, ax);   // 8caa mov word ptr [0x2096], ax
    IW(0x2190, 15402);   // 8cad mov word ptr [0x2190], 0x3c2a
    pose8318();   // 8cb3 call 0x8318
    return;   // 8cb6 ret
  L_8cb7: ca = ax; cb = 40;   // 8cb7 cmp ax, 0x28
    if (ca > cb) goto L_8ccc;   // 8cba ja 0x8ccc
    IW(0x2096, 0);   // 8cbc mov word ptr [0x2096], 0
    IW(0x2190, 15417);   // 8cc2 mov word ptr [0x2190], 0x3c39
    pose8318();   // 8cc8 call 0x8318
    return;   // 8ccb ret
  L_8ccc: dx = 60;   // 8ccc mov dx, 0x3c
    dx = (uint16_t)(dx - ax);   // 8ccf sub dx, ax
    dx = (uint16_t)(dx >> 2);   // 8cd1 shr dx, 2
    IW(0x2096, dx);   // 8cd4 mov word ptr [0x2096], dx
    IW(0x2190, 15402);   // 8cd8 mov word ptr [0x2190], 0x3c2a
    pose8318();   // 8cde call 0x8318
    return;   // 8ce1 ret
  L_8ce2: ca = IR(0x558d); cb = 2;   // 8ce2 cmp word ptr [0x558d], 2
    if (ca == cb) goto L_8cec;   // 8ce7 je 0x8cec
    goto L_9226;   // 8ce9 jmp 0x9226
  L_8cec: ca = IR(0x2098); cb = 200;   // 8cec cmp word ptr [0x2098], 0xc8
    if (ca <= cb) goto L_8cf7;   // 8cf2 jbe 0x8cf7
    goto L_8de6;   // 8cf4 jmp 0x8de6
  L_8cf7: ax = IR(0x2070);   // 8cf7 mov ax, word ptr [0x2070]
    ax = (uint16_t)(ax >> 5);   // 8cfa shr ax, 5
    ax = (uint16_t)(ax - 8);   // 8cfd sub ax, 8
    IW(0x21ef, ax);   // 8d00 mov word ptr [0x21ef], ax
    ax = IR(0x2072);   // 8d03 mov ax, word ptr [0x2072]
    ax = (uint16_t)(ax >> 5);   // 8d06 shr ax, 5
    IW(0x21f1, ax);   // 8d09 mov word ptr [0x21f1], ax
    al = idleF(IR(0x21ef), IR(0x21f1));   // 8d0c call 0xf78e
    ca = al; cb = 0;   // 8d0f cmp al, 0
    if (ca != cb) goto L_8d35;   // 8d11 jne 0x8d35
    IW(0x21ef, (uint16_t)(IR(0x21ef) - 1));   // 8d13 dec word ptr [0x21ef]
    al = idleF(IR(0x21ef), IR(0x21f1));   // 8d17 call 0xf78e
    ca = al; cb = 0;   // 8d1a cmp al, 0
    if (ca == cb) goto L_8d25;   // 8d1c je 0x8d25
    IW(0x2070, (uint16_t)(IR(0x2070) - 32));   // 8d1e sub word ptr [0x2070], 0x20
    goto L_8d35;   // 8d23 jmp 0x8d35
  L_8d25: IW(0x21ef, (uint16_t)(IR(0x21ef) - 1));   // 8d25 dec word ptr [0x21ef]
    al = idleF(IR(0x21ef), IR(0x21f1));   // 8d29 call 0xf78e
    ca = al; cb = 0;   // 8d2c cmp al, 0
    if (ca == cb) goto L_8d6d;   // 8d2e je 0x8d6d
    IW(0x2070, (uint16_t)(IR(0x2070) - 32));   // 8d30 sub word ptr [0x2070], 0x20
  L_8d35: ax = IR(0x2098);   // 8d35 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 8d38 sub ax, 0x3c
    ca = ax; cb = 5;   // 8d3b cmp ax, 5
    if (ca > cb) goto L_8d50;   // 8d3e ja 0x8d50
    IW(0x2096, 0);   // 8d40 mov word ptr [0x2096], 0
    IW(0x2190, 16676);   // 8d46 mov word ptr [0x2190], 0x4124
    pose8318();   // 8d4c call 0x8318
    return;   // 8d4f ret
  L_8d50: ca = IR(0x2098); cb = 101;   // 8d50 cmp word ptr [0x2098], 0x65
    if (ca < cb) goto L_8d5d;   // 8d55 jb 0x8d5d
    IW(0x2098, 201);   // 8d57 mov word ptr [0x2098], 0xc9
  L_8d5d: IW(0x2096, 0);   // 8d5d mov word ptr [0x2096], 0
    IW(0x2190, 17923);   // 8d63 mov word ptr [0x2190], 0x4603
    pose8318();   // 8d69 call 0x8318
    return;   // 8d6c ret
  L_8d6d: ax = IR(0x2070);   // 8d6d mov ax, word ptr [0x2070]
    ax = (uint16_t)(ax >> 5);   // 8d70 shr ax, 5
    ax = (uint16_t)(ax + 8);   // 8d73 add ax, 8
    IW(0x21ef, ax);   // 8d76 mov word ptr [0x21ef], ax
    ax = IR(0x2072);   // 8d79 mov ax, word ptr [0x2072]
    ax = (uint16_t)(ax >> 5);   // 8d7c shr ax, 5
    IW(0x21f1, ax);   // 8d7f mov word ptr [0x21f1], ax
    al = idleF(IR(0x21ef), IR(0x21f1));   // 8d82 call 0xf78e
    ca = al; cb = 0;   // 8d85 cmp al, 0
    if (ca != cb) goto L_8dae;   // 8d87 jne 0x8dae
    IW(0x21ef, (uint16_t)(IR(0x21ef) + 1));   // 8d89 inc word ptr [0x21ef]
    al = idleF(IR(0x21ef), IR(0x21f1));   // 8d8d call 0xf78e
    ca = al; cb = 0;   // 8d90 cmp al, 0
    if (ca == cb) goto L_8d9b;   // 8d92 je 0x8d9b
    IW(0x2070, (uint16_t)(IR(0x2070) + 32));   // 8d94 add word ptr [0x2070], 0x20
    goto L_8dae;   // 8d99 jmp 0x8dae
  L_8d9b: IW(0x21ef, (uint16_t)(IR(0x21ef) + 1));   // 8d9b inc word ptr [0x21ef]
    al = idleF(IR(0x21ef), IR(0x21f1));   // 8d9f call 0xf78e
    ca = al; cb = 0;   // 8da2 cmp al, 0
    if (ca != cb) goto L_8da9;   // 8da4 jne 0x8da9
    goto L_8f39;   // 8da6 jmp 0x8f39
  L_8da9: IW(0x2070, (uint16_t)(IR(0x2070) + 32));   // 8da9 add word ptr [0x2070], 0x20
  L_8dae: ax = IR(0x2098);   // 8dae mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 8db1 sub ax, 0x3c
    ca = ax; cb = 5;   // 8db4 cmp ax, 5
    if (ca > cb) goto L_8dc9;   // 8db7 ja 0x8dc9
    IW(0x2096, 0);   // 8db9 mov word ptr [0x2096], 0
    IW(0x2190, 24000);   // 8dbf mov word ptr [0x2190], 0x5dc0
    pose8318();   // 8dc5 call 0x8318
    return;   // 8dc8 ret
  L_8dc9: ca = IR(0x2098); cb = 101;   // 8dc9 cmp word ptr [0x2098], 0x65
    if (ca < cb) goto L_8dd6;   // 8dce jb 0x8dd6
    IW(0x2098, 201);   // 8dd0 mov word ptr [0x2098], 0xc9
  L_8dd6: IW(0x2096, 0);   // 8dd6 mov word ptr [0x2096], 0
    IW(0x2190, 24003);   // 8ddc mov word ptr [0x2190], 0x5dc3
    pose8318();   // 8de2 call 0x8318
    return;   // 8de5 ret
  L_8de6: ca = IR(0x2190); cb = 24000;   // 8de6 cmp word ptr [0x2190], 0x5dc0
    if (ca < cb) goto L_8df1;   // 8dec jb 0x8df1
    goto L_8e95;   // 8dee jmp 0x8e95
  L_8df1: ax = IR(0x2070);   // 8df1 mov ax, word ptr [0x2070]
    ax = (uint16_t)(ax >> 5);   // 8df4 shr ax, 5
    ax = (uint16_t)(ax - 8);   // 8df7 sub ax, 8
    IW(0x21ef, ax);   // 8dfa mov word ptr [0x21ef], ax
    ax = IR(0x2072);   // 8dfd mov ax, word ptr [0x2072]
    ax = (uint16_t)(ax >> 5);   // 8e00 shr ax, 5
    IW(0x21f1, ax);   // 8e03 mov word ptr [0x21f1], ax
    al = idleF(IR(0x21ef), IR(0x21f1));   // 8e06 call 0xf78e
    ca = al; cb = 0;   // 8e09 cmp al, 0
    if (ca == cb) goto L_8e10;   // 8e0b je 0x8e10
    goto L_8d50;   // 8e0d jmp 0x8d50
  L_8e10: ax = IR(0x2098);   // 8e10 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 201);   // 8e13 sub ax, 0xc9
    ca = ax; cb = 5;   // 8e16 cmp ax, 5
    if (ca > cb) goto L_8e2b;   // 8e19 ja 0x8e2b
    IW(0x2096, 0);   // 8e1b mov word ptr [0x2096], 0
    IW(0x2190, 17926);   // 8e21 mov word ptr [0x2190], 0x4606
    pose8318();   // 8e27 call 0x8318
    return;   // 8e2a ret
  L_8e2b: ca = ax; cb = 10;   // 8e2b cmp ax, 0xa
    if (ca > cb) goto L_8e40;   // 8e2e ja 0x8e40
    IW(0x2096, 0);   // 8e30 mov word ptr [0x2096], 0
    IW(0x2190, 17929);   // 8e36 mov word ptr [0x2190], 0x4609
    pose8318();   // 8e3c call 0x8318
    return;   // 8e3f ret
  L_8e40: ca = ax; cb = 20;   // 8e40 cmp ax, 0x14
    if (ca > cb) goto L_8e55;   // 8e43 ja 0x8e55
    IW(0x2096, 0);   // 8e45 mov word ptr [0x2096], 0
    IW(0x2190, 17932);   // 8e4b mov word ptr [0x2190], 0x460c
    pose8318();   // 8e51 call 0x8318
    return;   // 8e54 ret
  L_8e55: ca = ax; cb = 30;   // 8e55 cmp ax, 0x1e
    if (ca > cb) goto L_8e6a;   // 8e58 ja 0x8e6a
    IW(0x2096, 0);   // 8e5a mov word ptr [0x2096], 0
    IW(0x2190, 17935);   // 8e60 mov word ptr [0x2190], 0x460f
    pose8318();   // 8e66 call 0x8318
    return;   // 8e69 ret
  L_8e6a: ca = ax; cb = 35;   // 8e6a cmp ax, 0x23
    if (ca > cb) goto L_8e7f;   // 8e6d ja 0x8e7f
    IW(0x2096, 0);   // 8e6f mov word ptr [0x2096], 0
    IW(0x2190, 17938);   // 8e75 mov word ptr [0x2190], 0x4612
    pose8318();   // 8e7b call 0x8318
    return;   // 8e7e ret
  L_8e7f: IW(0x2098, 0);   // 8e7f mov word ptr [0x2098], 0
    IW(0x2096, 0);   // 8e85 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 8e8b mov word ptr [0x2190], 0x191b
    pose8318();   // 8e91 call 0x8318
    return;   // 8e94 ret
  L_8e95: ax = IR(0x2070);   // 8e95 mov ax, word ptr [0x2070]
    ax = (uint16_t)(ax >> 5);   // 8e98 shr ax, 5
    ax = (uint16_t)(ax + 8);   // 8e9b add ax, 8
    IW(0x21ef, ax);   // 8e9e mov word ptr [0x21ef], ax
    ax = IR(0x2072);   // 8ea1 mov ax, word ptr [0x2072]
    ax = (uint16_t)(ax >> 5);   // 8ea4 shr ax, 5
    IW(0x21f1, ax);   // 8ea7 mov word ptr [0x21f1], ax
    al = idleF(IR(0x21ef), IR(0x21f1));   // 8eaa call 0xf78e
    ca = al; cb = 0;   // 8ead cmp al, 0
    if (ca == cb) goto L_8eb4;   // 8eaf je 0x8eb4
    goto L_8dc9;   // 8eb1 jmp 0x8dc9
  L_8eb4: ax = IR(0x2098);   // 8eb4 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 201);   // 8eb7 sub ax, 0xc9
    ca = ax; cb = 5;   // 8eba cmp ax, 5
    if (ca > cb) goto L_8ecf;   // 8ebd ja 0x8ecf
    IW(0x2096, 0);   // 8ebf mov word ptr [0x2096], 0
    IW(0x2190, 24006);   // 8ec5 mov word ptr [0x2190], 0x5dc6
    pose8318();   // 8ecb call 0x8318
    return;   // 8ece ret
  L_8ecf: ca = ax; cb = 10;   // 8ecf cmp ax, 0xa
    if (ca > cb) goto L_8ee4;   // 8ed2 ja 0x8ee4
    IW(0x2096, 0);   // 8ed4 mov word ptr [0x2096], 0
    IW(0x2190, 24009);   // 8eda mov word ptr [0x2190], 0x5dc9
    pose8318();   // 8ee0 call 0x8318
    return;   // 8ee3 ret
  L_8ee4: ca = ax; cb = 20;   // 8ee4 cmp ax, 0x14
    if (ca > cb) goto L_8ef9;   // 8ee7 ja 0x8ef9
    IW(0x2096, 0);   // 8ee9 mov word ptr [0x2096], 0
    IW(0x2190, 24012);   // 8eef mov word ptr [0x2190], 0x5dcc
    pose8318();   // 8ef5 call 0x8318
    return;   // 8ef8 ret
  L_8ef9: ca = ax; cb = 30;   // 8ef9 cmp ax, 0x1e
    if (ca > cb) goto L_8f0e;   // 8efc ja 0x8f0e
    IW(0x2096, 0);   // 8efe mov word ptr [0x2096], 0
    IW(0x2190, 24015);   // 8f04 mov word ptr [0x2190], 0x5dcf
    pose8318();   // 8f0a call 0x8318
    return;   // 8f0d ret
  L_8f0e: ca = ax; cb = 35;   // 8f0e cmp ax, 0x23
    if (ca > cb) goto L_8f23;   // 8f11 ja 0x8f23
    IW(0x2096, 0);   // 8f13 mov word ptr [0x2096], 0
    IW(0x2190, 24018);   // 8f19 mov word ptr [0x2190], 0x5dd2
    pose8318();   // 8f1f call 0x8318
    return;   // 8f22 ret
  L_8f23: IW(0x2098, 0);   // 8f23 mov word ptr [0x2098], 0
    IW(0x2096, 0);   // 8f29 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 8f2f mov word ptr [0x2190], 0x191b
    pose8318();   // 8f35 call 0x8318
    return;   // 8f38 ret
  L_8f39: ca = IR(0x18a3); cb = 1;   // 8f39 cmp word ptr [0x18a3], 1
    if ((int16_t)ca > (int16_t)cb) goto L_8f71;   // 8f3e jg 0x8f71
    ax = IR(0x2098);   // 8f40 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 8f43 sub ax, 0x3c
    ax = (uint16_t)(ax >> 2);   // 8f46 shr ax, 2
    ca = ax; cb = 4;   // 8f49 cmp ax, 4
    if (ca != cb) goto L_8f64;   // 8f4c jne 0x8f64
    IW(0x2096, 0);   // 8f4e mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 8f54 mov word ptr [0x2190], 0x191b
    pose8318();   // 8f5a call 0x8318
    IW(0x2098, 0);   // 8f5d mov word ptr [0x2098], 0
    return;   // 8f63 ret
  L_8f64: IW(0x2190, 24021);   // 8f64 mov word ptr [0x2190], 0x5dd5
    IW(0x2096, ax);   // 8f6a mov word ptr [0x2096], ax
    pose8318();   // 8f6d call 0x8318
    return;   // 8f70 ret
  L_8f71: ca = IR(0x18a3); cb = 3;   // 8f71 cmp word ptr [0x18a3], 3
    if ((int16_t)ca > (int16_t)cb) goto L_8fcb;   // 8f76 jg 0x8fcb
    ca = IR(0x189f); cb = 0;   // 8f78 cmp word ptr [0x189f], 0
    if (ca == cb) goto L_8fcb;   // 8f7d je 0x8fcb
    IW(0x189f, 2);   // 8f7f mov word ptr [0x189f], 2
    ax = IR(0x2098);   // 8f85 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 8f88 sub ax, 0x3c
    ca = ax; cb = 80;   // 8f8b cmp ax, 0x50
    if (ca < cb) goto L_8fa6;   // 8f8e jb 0x8fa6
    IW(0x2096, 0);   // 8f90 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 8f96 mov word ptr [0x2190], 0x191b
    pose8318();   // 8f9c call 0x8318
    IW(0x2098, 0);   // 8f9f mov word ptr [0x2098], 0
    return;   // 8fa5 ret
  L_8fa6: ca = (uint16_t)(ax & 8); cb = 0;   // 8fa6 test ax, 8
    if (ca != cb) goto L_8fbb;   // 8fa9 jne 0x8fbb
    IW(0x2190, 24033);   // 8fab mov word ptr [0x2190], 0x5de1
    IW(0x2096, 0);   // 8fb1 mov word ptr [0x2096], 0
    pose8318();   // 8fb7 call 0x8318
    return;   // 8fba ret
  L_8fbb: IW(0x2190, 24036);   // 8fbb mov word ptr [0x2190], 0x5de4
    IW(0x2096, 0);   // 8fc1 mov word ptr [0x2096], 0
    pose8318();   // 8fc7 call 0x8318
    return;   // 8fca ret
  L_8fcb: ca = IR(0x18a3); cb = 4;   // 8fcb cmp word ptr [0x18a3], 4
    if ((int16_t)ca <= (int16_t)cb) goto L_8fd5;   // 8fd0 jle 0x8fd5
    goto L_90be;   // 8fd2 jmp 0x90be
  L_8fd5: ax = IR(0x2098);   // 8fd5 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 8fd8 sub ax, 0x3c
    ca = ax; cb = 115;   // 8fdb cmp ax, 0x73
    if (ca < cb) goto L_8ff6;   // 8fde jb 0x8ff6
    IW(0x2096, 0);   // 8fe0 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 8fe6 mov word ptr [0x2190], 0x191b
    pose8318();   // 8fec call 0x8318
    IW(0x2098, 0);   // 8fef mov word ptr [0x2098], 0
    return;   // 8ff5 ret
  L_8ff6: ca = ax; cb = 5;   // 8ff6 cmp ax, 5
    if (ca >= cb) goto L_900b;   // 8ff9 jae 0x900b
    IW(0x2190, 25280);   // 8ffb mov word ptr [0x2190], 0x62c0
    IW(0x2096, 0);   // 9001 mov word ptr [0x2096], 0
    pose8318();   // 9007 call 0x8318
    return;   // 900a ret
  L_900b: ca = ax; cb = 10;   // 900b cmp ax, 0xa
    if (ca >= cb) goto L_9020;   // 900e jae 0x9020
    IW(0x2190, 25283);   // 9010 mov word ptr [0x2190], 0x62c3
    IW(0x2096, 0);   // 9016 mov word ptr [0x2096], 0
    pose8318();   // 901c call 0x8318
    return;   // 901f ret
  L_9020: ca = ax; cb = 100;   // 9020 cmp ax, 0x64
    if (ca >= cb) goto L_907e;   // 9023 jae 0x907e
    ax = (uint16_t)(ax - 10);   // 9025 sub ax, 0xa
    dx = 0;   // 9028 xor dx, dx
    cx = 12;   // 902a mov cx, 0xc
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 902d div cx
    ca = dx; cb = 3;   // 902f cmp dx, 3
    if (ca >= cb) goto L_9044;   // 9032 jae 0x9044
    IW(0x2190, 25286);   // 9034 mov word ptr [0x2190], 0x62c6
    IW(0x2096, 0);   // 903a mov word ptr [0x2096], 0
    pose8318();   // 9040 call 0x8318
    return;   // 9043 ret
  L_9044: ca = dx; cb = 6;   // 9044 cmp dx, 6
    if (ca >= cb) goto L_9059;   // 9047 jae 0x9059
    IW(0x2190, 25289);   // 9049 mov word ptr [0x2190], 0x62c9
    IW(0x2096, 0);   // 904f mov word ptr [0x2096], 0
    pose8318();   // 9055 call 0x8318
    return;   // 9058 ret
  L_9059: ca = dx; cb = 9;   // 9059 cmp dx, 9
    if (ca >= cb) goto L_906e;   // 905c jae 0x906e
    IW(0x2190, 25292);   // 905e mov word ptr [0x2190], 0x62cc
    IW(0x2096, 0);   // 9064 mov word ptr [0x2096], 0
    pose8318();   // 906a call 0x8318
    return;   // 906d ret
  L_906e: IW(0x2190, 25289);   // 906e mov word ptr [0x2190], 0x62c9
    IW(0x2096, 0);   // 9074 mov word ptr [0x2096], 0
    pose8318();   // 907a call 0x8318
    return;   // 907d ret
  L_907e: ca = ax; cb = 105;   // 907e cmp ax, 0x69
    if (ca >= cb) goto L_9093;   // 9081 jae 0x9093
    IW(0x2190, 25283);   // 9083 mov word ptr [0x2190], 0x62c3
    IW(0x2096, 0);   // 9089 mov word ptr [0x2096], 0
    pose8318();   // 908f call 0x8318
    return;   // 9092 ret
  L_9093: ca = ax; cb = 110;   // 9093 cmp ax, 0x6e
    if (ca >= cb) goto L_90a8;   // 9096 jae 0x90a8
    IW(0x2190, 25280);   // 9098 mov word ptr [0x2190], 0x62c0
    IW(0x2096, 0);   // 909e mov word ptr [0x2096], 0
    pose8318();   // 90a4 call 0x8318
    return;   // 90a7 ret
  L_90a8: IW(0x2096, 0);   // 90a8 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 90ae mov word ptr [0x2190], 0x191b
    pose8318();   // 90b4 call 0x8318
    IW(0x2098, 0);   // 90b7 mov word ptr [0x2098], 0
    return;   // 90bd ret
  L_90be: ca = IR(0x18a3); cb = 5;   // 90be cmp word ptr [0x18a3], 5
    if ((int16_t)ca > (int16_t)cb) goto L_90f6;   // 90c3 jg 0x90f6
    ax = IR(0x2098);   // 90c5 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 90c8 sub ax, 0x3c
    ca = ax; cb = 30;   // 90cb cmp ax, 0x1e
    if (ca > cb) goto L_90e0;   // 90ce ja 0x90e0
    IW(0x2096, 0);   // 90d0 mov word ptr [0x2096], 0
    IW(0x2190, 3888);   // 90d6 mov word ptr [0x2190], 0xf30
    pose8318();   // 90dc call 0x8318
    return;   // 90df ret
  L_90e0: IW(0x2096, 0);   // 90e0 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 90e6 mov word ptr [0x2190], 0x191b
    pose8318();   // 90ec call 0x8318
    IW(0x2098, 0);   // 90ef mov word ptr [0x2098], 0
    return;   // 90f5 ret
  L_90f6: ca = IR(0x18a3); cb = 6;   // 90f6 cmp word ptr [0x18a3], 6
    if ((int16_t)ca > (int16_t)cb) goto L_9157;   // 90fb jg 0x9157
    ax = IR(0x2098);   // 90fd mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 9100 sub ax, 0x3c
    ca = ax; cb = 48;   // 9103 cmp ax, 0x30
    if (ca >= cb) goto L_9141;   // 9106 jae 0x9141
    dx = 0;   // 9108 xor dx, dx
    cx = 16;   // 910a mov cx, 0x10
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 910d div cx
    ax = dx;   // 910f mov ax, dx
    ca = ax; cb = 6;   // 9111 cmp ax, 6
    if (ca >= cb) goto L_912a;   // 9114 jae 0x912a
    dx = 0;   // 9116 xor dx, dx
    cx = 2;   // 9118 mov cx, 2
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 911b div cx
    IW(0x2096, ax);   // 911d mov word ptr [0x2096], ax
    IW(0x2190, 6451);   // 9120 mov word ptr [0x2190], 0x1933
    pose8318();   // 9126 call 0x8318
    return;   // 9129 ret
  L_912a: ax = (uint16_t)(ax - 6);   // 912a sub ax, 6
    dx = 0;   // 912d xor dx, dx
    cx = 2;   // 912f mov cx, 2
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 9132 div cx
    IW(0x2096, ax);   // 9134 mov word ptr [0x2096], ax
    IW(0x2190, 7719);   // 9137 mov word ptr [0x2190], 0x1e27
    pose8318();   // 913d call 0x8318
    return;   // 9140 ret
  L_9141: IW(0x2096, 0);   // 9141 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 9147 mov word ptr [0x2190], 0x191b
    pose8318();   // 914d call 0x8318
    IW(0x2098, 0);   // 9150 mov word ptr [0x2098], 0
    return;   // 9156 ret
  L_9157: ca = IR(0x18a3); cb = 7;   // 9157 cmp word ptr [0x18a3], 7
    if ((int16_t)ca > (int16_t)cb) goto L_91b8;   // 915c jg 0x91b8
    ax = IR(0x2098);   // 915e mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 9161 sub ax, 0x3c
    ca = ax; cb = 96;   // 9164 cmp ax, 0x60
    if (ca >= cb) goto L_91a2;   // 9167 jae 0x91a2
    dx = 0;   // 9169 xor dx, dx
    cx = 24;   // 916b mov cx, 0x18
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 916e div cx
    ax = dx;   // 9170 mov ax, dx
    ca = ax; cb = 6;   // 9172 cmp ax, 6
    if (ca >= cb) goto L_918b;   // 9175 jae 0x918b
    dx = 0;   // 9177 xor dx, dx
    cx = 3;   // 9179 mov cx, 3
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 917c div cx
    IW(0x2096, ax);   // 917e mov word ptr [0x2096], ax
    IW(0x2190, 7734);   // 9181 mov word ptr [0x2190], 0x1e36
    pose8318();   // 9187 call 0x8318
    return;   // 918a ret
  L_918b: ax = (uint16_t)(ax - 6);   // 918b sub ax, 6
    dx = 0;   // 918e xor dx, dx
    cx = 3;   // 9190 mov cx, 3
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 9193 div cx
    IW(0x2096, ax);   // 9195 mov word ptr [0x2096], ax
    IW(0x2190, 8999);   // 9198 mov word ptr [0x2190], 0x2327
    pose8318();   // 919e call 0x8318
    return;   // 91a1 ret
  L_91a2: IW(0x2096, 0);   // 91a2 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 91a8 mov word ptr [0x2190], 0x191b
    pose8318();   // 91ae call 0x8318
    IW(0x2098, 0);   // 91b1 mov word ptr [0x2098], 0
    return;   // 91b7 ret
  L_91b8: ax = IR(0x2098);   // 91b8 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 91bb sub ax, 0x3c
    ca = ax; cb = 96;   // 91be cmp ax, 0x60
    if (ca >= cb) goto L_9210;   // 91c1 jae 0x9210
    ca = ax; cb = 5;   // 91c3 cmp ax, 5
    if (ca >= cb) goto L_91d8;   // 91c6 jae 0x91d8
    IW(0x2096, 0);   // 91c8 mov word ptr [0x2096], 0
    IW(0x2190, 11568);   // 91ce mov word ptr [0x2190], 0x2d30
    pose8318();   // 91d4 call 0x8318
    return;   // 91d7 ret
  L_91d8: ca = ax; cb = 90;   // 91d8 cmp ax, 0x5a
    if (ca <= cb) goto L_91ed;   // 91db jbe 0x91ed
    IW(0x2096, 0);   // 91dd mov word ptr [0x2096], 0
    IW(0x2190, 11568);   // 91e3 mov word ptr [0x2190], 0x2d30
    pose8318();   // 91e9 call 0x8318
    return;   // 91ec ret
  L_91ed: ax = (uint16_t)(ax - 5);   // 91ed sub ax, 5
    dx = 0;   // 91f0 xor dx, dx
    cx = 16;   // 91f2 mov cx, 0x10
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 91f5 div cx
    dx = (uint16_t)(dx >> 2);   // 91f7 shr dx, 2
    ca = dx; cb = 3;   // 91fa cmp dx, 3
    if (ca != cb) goto L_9202;   // 91fd jne 0x9202
    dx = 1;   // 91ff mov dx, 1
  L_9202: IW(0x2096, dx);   // 9202 mov word ptr [0x2096], dx
    IW(0x2190, 11571);   // 9206 mov word ptr [0x2190], 0x2d33
    pose8318();   // 920c call 0x8318
    return;   // 920f ret
  L_9210: IW(0x2096, 0);   // 9210 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 9216 mov word ptr [0x2190], 0x191b
    pose8318();   // 921c call 0x8318
    IW(0x2098, 0);   // 921f mov word ptr [0x2098], 0
    return;   // 9225 ret
  L_9226: ca = IR(0x558d); cb = 4;   // 9226 cmp word ptr [0x558d], 4
    if (ca == cb) goto L_9230;   // 922b je 0x9230
    goto L_9882;   // 922d jmp 0x9882
  L_9230: ca = IR(0x18a3); cb = 2;   // 9230 cmp word ptr [0x18a3], 2
    if (ca == cb) goto L_923a;   // 9235 je 0x923a
    goto L_92bf;   // 9237 jmp 0x92bf
  L_923a: ax = IR(0x2098);   // 923a mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 923d sub ax, 0x3c
    ca = ax; cb = 60;   // 9240 cmp ax, 0x3c
    if (ca < cb) goto L_925b;   // 9243 jb 0x925b
    IW(0x2096, 0);   // 9245 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 924b mov word ptr [0x2190], 0x191b
    pose8318();   // 9251 call 0x8318
    IW(0x2098, 0);   // 9254 mov word ptr [0x2098], 0
    return;   // 925a ret
  L_925b: ca = ax; cb = 5;   // 925b cmp ax, 5
    if (ca > cb) goto L_9270;   // 925e ja 0x9270
    IW(0x2096, 0);   // 9260 mov word ptr [0x2096], 0
    IW(0x2190, 25295);   // 9266 mov word ptr [0x2190], 0x62cf
    pose8318();   // 926c call 0x8318
    return;   // 926f ret
  L_9270: ca = ax; cb = 10;   // 9270 cmp ax, 0xa
    if (ca > cb) goto L_9285;   // 9273 ja 0x9285
    IW(0x2096, 0);   // 9275 mov word ptr [0x2096], 0
    IW(0x2190, 25298);   // 927b mov word ptr [0x2190], 0x62d2
    pose8318();   // 9281 call 0x8318
    return;   // 9284 ret
  L_9285: ca = ax; cb = 50;   // 9285 cmp ax, 0x32
    if (ca > cb) goto L_929a;   // 9288 ja 0x929a
    IW(0x2096, 0);   // 928a mov word ptr [0x2096], 0
    IW(0x2190, 25301);   // 9290 mov word ptr [0x2190], 0x62d5
    pose8318();   // 9296 call 0x8318
    return;   // 9299 ret
  L_929a: ca = ax; cb = 55;   // 929a cmp ax, 0x37
    if (ca > cb) goto L_92af;   // 929d ja 0x92af
    IW(0x2096, 0);   // 929f mov word ptr [0x2096], 0
    IW(0x2190, 25298);   // 92a5 mov word ptr [0x2190], 0x62d2
    pose8318();   // 92ab call 0x8318
    return;   // 92ae ret
  L_92af: IW(0x2096, 0);   // 92af mov word ptr [0x2096], 0
    IW(0x2190, 25295);   // 92b5 mov word ptr [0x2190], 0x62cf
    pose8318();   // 92bb call 0x8318
    return;   // 92be ret
  L_92bf: ca = IR(0x18a3); cb = 1;   // 92bf cmp word ptr [0x18a3], 1
    if (ca == cb) goto L_92c9;   // 92c4 je 0x92c9
    goto L_9380;   // 92c6 jmp 0x9380
  L_92c9: ca = IR(0x18a1); cb = 0;   // 92c9 cmp word ptr [0x18a1], 0
    if (ca != cb) goto L_92e6;   // 92ce jne 0x92e6
    IW(0x2096, 0);   // 92d0 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 92d6 mov word ptr [0x2190], 0x191b
    pose8318();   // 92dc call 0x8318
    IW(0x2098, 0);   // 92df mov word ptr [0x2098], 0
    return;   // 92e5 ret
  L_92e6: ca = IR(0x209a); cb = 0;   // 92e6 cmp word ptr [0x209a], 0
    if (ca == cb) goto L_9303;   // 92eb je 0x9303
    IW(0x2096, 0);   // 92ed mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 92f3 mov word ptr [0x2190], 0x191b
    pose8318();   // 92f9 call 0x8318
    IW(0x2098, 0);   // 92fc mov word ptr [0x2098], 0
    return;   // 9302 ret
  L_9303: IW(0x18a1, 2);   // 9303 mov word ptr [0x18a1], 2
    ax = IR(0x2098);   // 9309 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 930c sub ax, 0x3c
    ca = ax; cb = 80;   // 930f cmp ax, 0x50
    if (ca < cb) goto L_932a;   // 9312 jb 0x932a
    IW(0x2096, 0);   // 9314 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 931a mov word ptr [0x2190], 0x191b
    pose8318();   // 9320 call 0x8318
    IW(0x2098, 0);   // 9323 mov word ptr [0x2098], 0
    return;   // 9329 ret
  L_932a: dx = 0;   // 932a xor dx, dx
    cx = 12;   // 932c mov cx, 0xc
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 932f div cx
    ca = dx; cb = 3;   // 9331 cmp dx, 3
    if (ca > cb) goto L_9346;   // 9334 ja 0x9346
    IW(0x2096, 0);   // 9336 mov word ptr [0x2096], 0
    IW(0x2190, 25316);   // 933c mov word ptr [0x2190], 0x62e4
    pose8318();   // 9342 call 0x8318
    return;   // 9345 ret
  L_9346: ca = dx; cb = 6;   // 9346 cmp dx, 6
    if (ca > cb) goto L_935b;   // 9349 ja 0x935b
    IW(0x2096, 0);   // 934b mov word ptr [0x2096], 0
    IW(0x2190, 26560);   // 9351 mov word ptr [0x2190], 0x67c0
    pose8318();   // 9357 call 0x8318
    return;   // 935a ret
  L_935b: ca = dx; cb = 9;   // 935b cmp dx, 9
    if (ca > cb) goto L_9370;   // 935e ja 0x9370
    IW(0x2096, 0);   // 9360 mov word ptr [0x2096], 0
    IW(0x2190, 26563);   // 9366 mov word ptr [0x2190], 0x67c3
    pose8318();   // 936c call 0x8318
    return;   // 936f ret
  L_9370: IW(0x2096, 0);   // 9370 mov word ptr [0x2096], 0
    IW(0x2190, 26560);   // 9376 mov word ptr [0x2190], 0x67c0
    pose8318();   // 937c call 0x8318
    return;   // 937f ret
  L_9380: ca = IR(0x18a3); cb = 0;   // 9380 cmp word ptr [0x18a3], 0
    if (ca == cb) goto L_938a;   // 9385 je 0x938a
    goto L_9456;   // 9387 jmp 0x9456
  L_938a: ca = IR(0x18a1); cb = 0;   // 938a cmp word ptr [0x18a1], 0
    if (ca != cb) goto L_93a7;   // 938f jne 0x93a7
    IW(0x2096, 0);   // 9391 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 9397 mov word ptr [0x2190], 0x191b
    pose8318();   // 939d call 0x8318
    IW(0x2098, 0);   // 93a0 mov word ptr [0x2098], 0
    return;   // 93a6 ret
  L_93a7: ca = IR(0x209a); cb = 0;   // 93a7 cmp word ptr [0x209a], 0
    if (ca == cb) goto L_93c4;   // 93ac je 0x93c4
    IW(0x2096, 0);   // 93ae mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 93b4 mov word ptr [0x2190], 0x191b
    pose8318();   // 93ba call 0x8318
    IW(0x2098, 0);   // 93bd mov word ptr [0x2098], 0
    return;   // 93c3 ret
  L_93c4: IW(0x18a1, 2);   // 93c4 mov word ptr [0x18a1], 2
    ax = IR(0x2098);   // 93ca mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 93cd sub ax, 0x3c
    ca = ax; cb = 60;   // 93d0 cmp ax, 0x3c
    if (ca < cb) goto L_93eb;   // 93d3 jb 0x93eb
    IW(0x2096, 0);   // 93d5 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 93db mov word ptr [0x2190], 0x191b
    pose8318();   // 93e1 call 0x8318
    IW(0x2098, 0);   // 93e4 mov word ptr [0x2098], 0
    return;   // 93ea ret
  L_93eb: ca = ax; cb = 5;   // 93eb cmp ax, 5
    if (ca > cb) goto L_9400;   // 93ee ja 0x9400
    IW(0x2096, 0);   // 93f0 mov word ptr [0x2096], 0
    IW(0x2190, 25304);   // 93f6 mov word ptr [0x2190], 0x62d8
    pose8318();   // 93fc call 0x8318
    return;   // 93ff ret
  L_9400: ca = ax; cb = 55;   // 9400 cmp ax, 0x37
    if (ca < cb) goto L_9415;   // 9403 jb 0x9415
    IW(0x2096, 0);   // 9405 mov word ptr [0x2096], 0
    IW(0x2190, 25304);   // 940b mov word ptr [0x2190], 0x62d8
    pose8318();   // 9411 call 0x8318
    return;   // 9414 ret
  L_9415: dx = 0;   // 9415 xor dx, dx
    cx = 6;   // 9417 mov cx, 6
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 941a div cx
    ca = dx; cb = 2;   // 941c cmp dx, 2
    if (ca >= cb) goto L_9431;   // 941f jae 0x9431
    IW(0x2096, 0);   // 9421 mov word ptr [0x2096], 0
    IW(0x2190, 25307);   // 9427 mov word ptr [0x2190], 0x62db
    pose8318();   // 942d call 0x8318
    return;   // 9430 ret
  L_9431: ca = dx; cb = 4;   // 9431 cmp dx, 4
    if (ca >= cb) goto L_9446;   // 9434 jae 0x9446
    IW(0x2096, 0);   // 9436 mov word ptr [0x2096], 0
    IW(0x2190, 25310);   // 943c mov word ptr [0x2190], 0x62de
    pose8318();   // 9442 call 0x8318
    return;   // 9445 ret
  L_9446: IW(0x2096, 0);   // 9446 mov word ptr [0x2096], 0
    IW(0x2190, 25313);   // 944c mov word ptr [0x2190], 0x62e1
    pose8318();   // 9452 call 0x8318
    return;   // 9455 ret
  L_9456: ca = IR(0x18a3); cb = 3;   // 9456 cmp word ptr [0x18a3], 3
    if (ca == cb) goto L_9460;   // 945b je 0x9460
    goto L_9510;   // 945d jmp 0x9510
  L_9460: ca = IR(0x1899); cb = 1;   // 9460 cmp word ptr [0x1899], 1
    if (ca == cb) goto L_947d;   // 9465 je 0x947d
    IW(0x2096, 0);   // 9467 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 946d mov word ptr [0x2190], 0x191b
    pose8318();   // 9473 call 0x8318
    IW(0x2098, 0);   // 9476 mov word ptr [0x2098], 0
    return;   // 947c ret
  L_947d: ca = IR(0x209a); cb = 0;   // 947d cmp word ptr [0x209a], 0
    if (ca == cb) goto L_949a;   // 9482 je 0x949a
    IW(0x2096, 0);   // 9484 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 948a mov word ptr [0x2190], 0x191b
    pose8318();   // 9490 call 0x8318
    IW(0x2098, 0);   // 9493 mov word ptr [0x2098], 0
    return;   // 9499 ret
  L_949a: ax = IR(0x2098);   // 949a mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 949d sub ax, 0x3c
    ca = ax; cb = 60;   // 94a0 cmp ax, 0x3c
    if (ca < cb) goto L_94c1;   // 94a3 jb 0x94c1
    IW(0x2096, 0);   // 94a5 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 94ab mov word ptr [0x2190], 0x191b
    pose8318();   // 94b1 call 0x8318
    IW(0x2098, 0);   // 94b4 mov word ptr [0x2098], 0
    IW(0x1899, 0);   // 94ba mov word ptr [0x1899], 0
    return;   // 94c0 ret
  L_94c1: ca = ax; cb = 5;   // 94c1 cmp ax, 5
    if (ca > cb) goto L_94d6;   // 94c4 ja 0x94d6
    IW(0x2096, 0);   // 94c6 mov word ptr [0x2096], 0
    IW(0x2190, 9017);   // 94cc mov word ptr [0x2190], 0x2339
    pose8318();   // 94d2 call 0x8318
    return;   // 94d5 ret
  L_94d6: ca = ax; cb = 55;   // 94d6 cmp ax, 0x37
    if (ca < cb) goto L_94eb;   // 94d9 jb 0x94eb
    IW(0x2096, 0);   // 94db mov word ptr [0x2096], 0
    IW(0x2190, 9017);   // 94e1 mov word ptr [0x2190], 0x2339
    pose8318();   // 94e7 call 0x8318
    return;   // 94ea ret
  L_94eb: ca = (uint16_t)(ax & 8); cb = 0;   // 94eb test ax, 8
    if (ca == cb) goto L_9500;   // 94ee je 0x9500
    IW(0x2096, 0);   // 94f0 mov word ptr [0x2096], 0
    IW(0x2190, 2617);   // 94f6 mov word ptr [0x2190], 0xa39
    pose8318();   // 94fc call 0x8318
    return;   // 94ff ret
  L_9500: IW(0x2096, 0);   // 9500 mov word ptr [0x2096], 0
    IW(0x2190, 1337);   // 9506 mov word ptr [0x2190], 0x539
    pose8318();   // 950c call 0x8318
    return;   // 950f ret
  L_9510: ca = IR(0x18a3); cb = 4;   // 9510 cmp word ptr [0x18a3], 4
    if (ca == cb) goto L_951a;   // 9515 je 0x951a
    goto L_95bc;   // 9517 jmp 0x95bc
  L_951a: ca = IR(0x209a); cb = 0;   // 951a cmp word ptr [0x209a], 0
    if (ca == cb) goto L_9537;   // 951f je 0x9537
    IW(0x2096, 0);   // 9521 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 9527 mov word ptr [0x2190], 0x191b
    pose8318();   // 952d call 0x8318
    IW(0x2098, 0);   // 9530 mov word ptr [0x2098], 0
    return;   // 9536 ret
  L_9537: ax = IR(0x2098);   // 9537 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 953a sub ax, 0x3c
    ca = ax; cb = 60;   // 953d cmp ax, 0x3c
    if (ca < cb) goto L_9558;   // 9540 jb 0x9558
    IW(0x2096, 0);   // 9542 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 9548 mov word ptr [0x2190], 0x191b
    pose8318();   // 954e call 0x8318
    IW(0x2098, 0);   // 9551 mov word ptr [0x2098], 0
    return;   // 9557 ret
  L_9558: ca = ax; cb = 5;   // 9558 cmp ax, 5
    if (ca > cb) goto L_956d;   // 955b ja 0x956d
    IW(0x2096, 0);   // 955d mov word ptr [0x2096], 0
    IW(0x2190, 3879);   // 9563 mov word ptr [0x2190], 0xf27
    pose8318();   // 9569 call 0x8318
    return;   // 956c ret
  L_956d: ca = ax; cb = 10;   // 956d cmp ax, 0xa
    if (ca > cb) goto L_9582;   // 9570 ja 0x9582
    IW(0x2096, 0);   // 9572 mov word ptr [0x2096], 0
    IW(0x2190, 3882);   // 9578 mov word ptr [0x2190], 0xf2a
    pose8318();   // 957e call 0x8318
    return;   // 9581 ret
  L_9582: ca = ax; cb = 50;   // 9582 cmp ax, 0x32
    if (ca > cb) goto L_9597;   // 9585 ja 0x9597
    IW(0x2096, 0);   // 9587 mov word ptr [0x2096], 0
    IW(0x2190, 3885);   // 958d mov word ptr [0x2190], 0xf2d
    pose8318();   // 9593 call 0x8318
    return;   // 9596 ret
  L_9597: ca = ax; cb = 55;   // 9597 cmp ax, 0x37
    if (ca > cb) goto L_95ac;   // 959a ja 0x95ac
    IW(0x2096, 0);   // 959c mov word ptr [0x2096], 0
    IW(0x2190, 3882);   // 95a2 mov word ptr [0x2190], 0xf2a
    pose8318();   // 95a8 call 0x8318
    return;   // 95ab ret
  L_95ac: IW(0x2096, 0);   // 95ac mov word ptr [0x2096], 0
    IW(0x2190, 3879);   // 95b2 mov word ptr [0x2190], 0xf27
    pose8318();   // 95b8 call 0x8318
    return;   // 95bb ret
  L_95bc: ca = IR(0x18a3); cb = 5;   // 95bc cmp word ptr [0x18a3], 5
    if (ca == cb) goto L_95c6;   // 95c1 je 0x95c6
    goto L_9668;   // 95c3 jmp 0x9668
  L_95c6: ca = IR(0x209a); cb = 0;   // 95c6 cmp word ptr [0x209a], 0
    if (ca == cb) goto L_95e3;   // 95cb je 0x95e3
    IW(0x2096, 0);   // 95cd mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 95d3 mov word ptr [0x2190], 0x191b
    pose8318();   // 95d9 call 0x8318
    IW(0x2098, 0);   // 95dc mov word ptr [0x2098], 0
    return;   // 95e2 ret
  L_95e3: ax = IR(0x2098);   // 95e3 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 95e6 sub ax, 0x3c
    ca = ax; cb = 60;   // 95e9 cmp ax, 0x3c
    if (ca < cb) goto L_9604;   // 95ec jb 0x9604
    IW(0x2096, 0);   // 95ee mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 95f4 mov word ptr [0x2190], 0x191b
    pose8318();   // 95fa call 0x8318
    IW(0x2098, 0);   // 95fd mov word ptr [0x2098], 0
    return;   // 9603 ret
  L_9604: ca = ax; cb = 5;   // 9604 cmp ax, 5
    if (ca > cb) goto L_9619;   // 9607 ja 0x9619
    IW(0x2096, 0);   // 9609 mov word ptr [0x2096], 0
    IW(0x2190, 3891);   // 960f mov word ptr [0x2190], 0xf33
    pose8318();   // 9615 call 0x8318
    return;   // 9618 ret
  L_9619: ca = ax; cb = 10;   // 9619 cmp ax, 0xa
    if (ca > cb) goto L_962e;   // 961c ja 0x962e
    IW(0x2096, 0);   // 961e mov word ptr [0x2096], 0
    IW(0x2190, 3894);   // 9624 mov word ptr [0x2190], 0xf36
    pose8318();   // 962a call 0x8318
    return;   // 962d ret
  L_962e: ca = ax; cb = 50;   // 962e cmp ax, 0x32
    if (ca > cb) goto L_9643;   // 9631 ja 0x9643
    IW(0x2096, 0);   // 9633 mov word ptr [0x2096], 0
    IW(0x2190, 3897);   // 9639 mov word ptr [0x2190], 0xf39
    pose8318();   // 963f call 0x8318
    return;   // 9642 ret
  L_9643: ca = ax; cb = 55;   // 9643 cmp ax, 0x37
    if (ca > cb) goto L_9658;   // 9646 ja 0x9658
    IW(0x2096, 0);   // 9648 mov word ptr [0x2096], 0
    IW(0x2190, 3894);   // 964e mov word ptr [0x2190], 0xf36
    pose8318();   // 9654 call 0x8318
    return;   // 9657 ret
  L_9658: IW(0x2096, 0);   // 9658 mov word ptr [0x2096], 0
    IW(0x2190, 3891);   // 965e mov word ptr [0x2190], 0xf33
    pose8318();   // 9664 call 0x8318
    return;   // 9667 ret
  L_9668: ca = IR(0x18a3); cb = 6;   // 9668 cmp word ptr [0x18a3], 6
    if (ca == cb) goto L_9672;   // 966d je 0x9672
    goto L_9734;   // 966f jmp 0x9734
  L_9672: ca = IR(0x209a); cb = 0;   // 9672 cmp word ptr [0x209a], 0
    if (ca == cb) goto L_968f;   // 9677 je 0x968f
    IW(0x2096, 0);   // 9679 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 967f mov word ptr [0x2190], 0x191b
    pose8318();   // 9685 call 0x8318
    IW(0x2098, 0);   // 9688 mov word ptr [0x2098], 0
    return;   // 968e ret
  L_968f: ax = IR(0x2098);   // 968f mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 9692 sub ax, 0x3c
    ca = ax; cb = 160;   // 9695 cmp ax, 0xa0
    if (ca < cb) goto L_96b0;   // 9698 jb 0x96b0
    IW(0x2096, 0);   // 969a mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 96a0 mov word ptr [0x2190], 0x191b
    pose8318();   // 96a6 call 0x8318
    IW(0x2098, 0);   // 96a9 mov word ptr [0x2098], 0
    return;   // 96af ret
  L_96b0: ca = ax; cb = 35;   // 96b0 cmp ax, 0x23
    if (ca >= cb) goto L_96c9;   // 96b3 jae 0x96c9
    dx = 0;   // 96b5 xor dx, dx
    cx = 5;   // 96b7 mov cx, 5
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 96ba div cx
    IW(0x2096, ax);   // 96bc mov word ptr [0x2096], ax
    IW(0x2190, 5159);   // 96bf mov word ptr [0x2190], 0x1427
    pose8318();   // 96c5 call 0x8318
    return;   // 96c8 ret
  L_96c9: ca = ax; cb = 40;   // 96c9 cmp ax, 0x28
    if (ca > cb) goto L_96de;   // 96cc ja 0x96de
    IW(0x2096, 0);   // 96ce mov word ptr [0x2096], 0
    IW(0x2190, 6439);   // 96d4 mov word ptr [0x2190], 0x1927
    pose8318();   // 96da call 0x8318
    return;   // 96dd ret
  L_96de: dx = 0;   // 96de xor dx, dx
    cx = 16;   // 96e0 mov cx, 0x10
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 96e3 div cx
    ca = dx; cb = 4;   // 96e5 cmp dx, 4
    if (ca >= cb) goto L_96fa;   // 96e8 jae 0x96fa
    IW(0x2096, 0);   // 96ea mov word ptr [0x2096], 0
    IW(0x2190, 6442);   // 96f0 mov word ptr [0x2190], 0x192a
    pose8318();   // 96f6 call 0x8318
    return;   // 96f9 ret
  L_96fa: ca = dx; cb = 8;   // 96fa cmp dx, 8
    if (ca >= cb) goto L_970f;   // 96fd jae 0x970f
    IW(0x2096, 0);   // 96ff mov word ptr [0x2096], 0
    IW(0x2190, 6445);   // 9705 mov word ptr [0x2190], 0x192d
    pose8318();   // 970b call 0x8318
    return;   // 970e ret
  L_970f: ca = dx; cb = 12;   // 970f cmp dx, 0xc
    if (ca >= cb) goto L_9724;   // 9712 jae 0x9724
    IW(0x2096, 0);   // 9714 mov word ptr [0x2096], 0
    IW(0x2190, 6448);   // 971a mov word ptr [0x2190], 0x1930
    pose8318();   // 9720 call 0x8318
    return;   // 9723 ret
  L_9724: IW(0x2096, 0);   // 9724 mov word ptr [0x2096], 0
    IW(0x2190, 6445);   // 972a mov word ptr [0x2190], 0x192d
    pose8318();   // 9730 call 0x8318
    return;   // 9733 ret
  L_9734: ca = IR(0x18a3); cb = 7;   // 9734 cmp word ptr [0x18a3], 7
    if (ca == cb) goto L_973e;   // 9739 je 0x973e
    goto L_97d2;   // 973b jmp 0x97d2
  L_973e: ca = IR(0x209a); cb = 0;   // 973e cmp word ptr [0x209a], 0
    if (ca == cb) goto L_975b;   // 9743 je 0x975b
    IW(0x2096, 0);   // 9745 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 974b mov word ptr [0x2190], 0x191b
    pose8318();   // 9751 call 0x8318
    IW(0x2098, 0);   // 9754 mov word ptr [0x2098], 0
    return;   // 975a ret
  L_975b: ax = IR(0x2098);   // 975b mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 975e sub ax, 0x3c
    ca = ax; cb = 80;   // 9761 cmp ax, 0x50
    if (ca < cb) goto L_977c;   // 9764 jb 0x977c
    IW(0x2096, 0);   // 9766 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 976c mov word ptr [0x2190], 0x191b
    pose8318();   // 9772 call 0x8318
    IW(0x2098, 0);   // 9775 mov word ptr [0x2098], 0
    return;   // 977b ret
  L_977c: dx = 0;   // 977c xor dx, dx
    cx = 16;   // 977e mov cx, 0x10
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 9781 div cx
    ca = dx; cb = 4;   // 9783 cmp dx, 4
    if (ca >= cb) goto L_9798;   // 9786 jae 0x9798
    IW(0x2096, 0);   // 9788 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 978e mov word ptr [0x2190], 0x191b
    pose8318();   // 9794 call 0x8318
    return;   // 9797 ret
  L_9798: ca = dx; cb = 8;   // 9798 cmp dx, 8
    if (ca >= cb) goto L_97ad;   // 979b jae 0x97ad
    IW(0x2096, 0);   // 979d mov word ptr [0x2096], 0
    IW(0x2190, 5159);   // 97a3 mov word ptr [0x2190], 0x1427
    pose8318();   // 97a9 call 0x8318
    return;   // 97ac ret
  L_97ad: ca = dx; cb = 12;   // 97ad cmp dx, 0xc
    if (ca >= cb) goto L_97c2;   // 97b0 jae 0x97c2
    IW(0x2096, 0);   // 97b2 mov word ptr [0x2096], 0
    IW(0x2190, 5162);   // 97b8 mov word ptr [0x2190], 0x142a
    pose8318();   // 97be call 0x8318
    return;   // 97c1 ret
  L_97c2: IW(0x2096, 0);   // 97c2 mov word ptr [0x2096], 0
    IW(0x2190, 5159);   // 97c8 mov word ptr [0x2190], 0x1427
    pose8318();   // 97ce call 0x8318
    return;   // 97d1 ret
  L_97d2: ca = IR(0x189b); cb = 1;   // 97d2 cmp word ptr [0x189b], 1
    if (ca == cb) goto L_97ef;   // 97d7 je 0x97ef
    IW(0x2096, 0);   // 97d9 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 97df mov word ptr [0x2190], 0x191b
    pose8318();   // 97e5 call 0x8318
    IW(0x2098, 0);   // 97e8 mov word ptr [0x2098], 0
    return;   // 97ee ret
  L_97ef: ca = IR(0x209a); cb = 0;   // 97ef cmp word ptr [0x209a], 0
    if (ca == cb) goto L_980c;   // 97f4 je 0x980c
    IW(0x2096, 0);   // 97f6 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 97fc mov word ptr [0x2190], 0x191b
    pose8318();   // 9802 call 0x8318
    IW(0x2098, 0);   // 9805 mov word ptr [0x2098], 0
    return;   // 980b ret
  L_980c: ax = IR(0x2098);   // 980c mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 980f sub ax, 0x3c
    ca = ax; cb = 60;   // 9812 cmp ax, 0x3c
    if (ca < cb) goto L_9833;   // 9815 jb 0x9833
    IW(0x2096, 0);   // 9817 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 981d mov word ptr [0x2190], 0x191b
    pose8318();   // 9823 call 0x8318
    IW(0x2098, 0);   // 9826 mov word ptr [0x2098], 0
    IW(0x189b, 0);   // 982c mov word ptr [0x189b], 0
    return;   // 9832 ret
  L_9833: ca = ax; cb = 5;   // 9833 cmp ax, 5
    if (ca > cb) goto L_9848;   // 9836 ja 0x9848
    IW(0x2096, 0);   // 9838 mov word ptr [0x2096], 0
    IW(0x2190, 10279);   // 983e mov word ptr [0x2190], 0x2827
    pose8318();   // 9844 call 0x8318
    return;   // 9847 ret
  L_9848: ca = ax; cb = 55;   // 9848 cmp ax, 0x37
    if (ca < cb) goto L_985d;   // 984b jb 0x985d
    IW(0x2096, 0);   // 984d mov word ptr [0x2096], 0
    IW(0x2190, 10279);   // 9853 mov word ptr [0x2190], 0x2827
    pose8318();   // 9859 call 0x8318
    return;   // 985c ret
  L_985d: ca = (uint16_t)(ax & 8); cb = 0;   // 985d test ax, 8
    if (ca == cb) goto L_9872;   // 9860 je 0x9872
    IW(0x2096, 0);   // 9862 mov word ptr [0x2096], 0
    IW(0x2190, 10282);   // 9868 mov word ptr [0x2190], 0x282a
    pose8318();   // 986e call 0x8318
    return;   // 9871 ret
  L_9872: IW(0x2096, 0);   // 9872 mov word ptr [0x2096], 0
    IW(0x2190, 10285);   // 9878 mov word ptr [0x2190], 0x282d
    pose8318();   // 987e call 0x8318
    return;   // 9881 ret
  L_9882: ca = IR(0x18a3); cb = 0;   // 9882 cmp word ptr [0x18a3], 0
    if (ca != cb) goto L_98cf;   // 9887 jne 0x98cf
    ax = IR(0x2098);   // 9889 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 988c sub ax, 0x3c
    ca = ax; cb = 100;   // 988f cmp ax, 0x64
    if (ca < cb) goto L_98aa;   // 9892 jb 0x98aa
    IW(0x2096, 0);   // 9894 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 989a mov word ptr [0x2190], 0x191b
    pose8318();   // 98a0 call 0x8318
    IW(0x2098, 0);   // 98a3 mov word ptr [0x2098], 0
    return;   // 98a9 ret
  L_98aa: ca = (uint16_t)(ax & 8); cb = 0;   // 98aa test ax, 8
    if (ca == cb) goto L_98bf;   // 98ad je 0x98bf
    IW(0x2096, 0);   // 98af mov word ptr [0x2096], 0
    IW(0x2190, 22753);   // 98b5 mov word ptr [0x2190], 0x58e1
    pose8318();   // 98bb call 0x8318
    return;   // 98be ret
  L_98bf: IW(0x2096, 0);   // 98bf mov word ptr [0x2096], 0
    IW(0x2190, 22756);   // 98c5 mov word ptr [0x2190], 0x58e4
    pose8318();   // 98cb call 0x8318
    return;   // 98ce ret
  L_98cf: ca = IR(0x18a3); cb = 1;   // 98cf cmp word ptr [0x18a3], 1
    if (ca != cb) goto L_991c;   // 98d4 jne 0x991c
    ax = IR(0x2098);   // 98d6 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 98d9 sub ax, 0x3c
    ca = ax; cb = 100;   // 98dc cmp ax, 0x64
    if (ca < cb) goto L_98f7;   // 98df jb 0x98f7
    IW(0x2096, 0);   // 98e1 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 98e7 mov word ptr [0x2190], 0x191b
    pose8318();   // 98ed call 0x8318
    IW(0x2098, 0);   // 98f0 mov word ptr [0x2098], 0
    return;   // 98f6 ret
  L_98f7: ca = (uint16_t)(ax & 8); cb = 0;   // 98f7 test ax, 8
    if (ca == cb) goto L_990c;   // 98fa je 0x990c
    IW(0x2096, 0);   // 98fc mov word ptr [0x2096], 0
    IW(0x2190, 26593);   // 9902 mov word ptr [0x2190], 0x67e1
    pose8318();   // 9908 call 0x8318
    return;   // 990b ret
  L_990c: IW(0x2096, 0);   // 990c mov word ptr [0x2096], 0
    IW(0x2190, 26596);   // 9912 mov word ptr [0x2190], 0x67e4
    pose8318();   // 9918 call 0x8318
    return;   // 991b ret
  L_991c: ca = IR(0x18a3); cb = 2;   // 991c cmp word ptr [0x18a3], 2
    if (ca == cb) goto L_9926;   // 9921 je 0x9926
    goto L_99ab;   // 9923 jmp 0x99ab
  L_9926: ax = IR(0x2098);   // 9926 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 9929 sub ax, 0x3c
    ca = ax; cb = 60;   // 992c cmp ax, 0x3c
    if (ca < cb) goto L_9947;   // 992f jb 0x9947
    IW(0x2096, 0);   // 9931 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 9937 mov word ptr [0x2190], 0x191b
    pose8318();   // 993d call 0x8318
    IW(0x2098, 0);   // 9940 mov word ptr [0x2098], 0
    return;   // 9946 ret
  L_9947: ca = ax; cb = 5;   // 9947 cmp ax, 5
    if (ca >= cb) goto L_995c;   // 994a jae 0x995c
    IW(0x2096, 0);   // 994c mov word ptr [0x2096], 0
    IW(0x2190, 26584);   // 9952 mov word ptr [0x2190], 0x67d8
    pose8318();   // 9958 call 0x8318
    return;   // 995b ret
  L_995c: ca = ax; cb = 10;   // 995c cmp ax, 0xa
    if (ca >= cb) goto L_9971;   // 995f jae 0x9971
    IW(0x2096, 0);   // 9961 mov word ptr [0x2096], 0
    IW(0x2190, 26587);   // 9967 mov word ptr [0x2190], 0x67db
    pose8318();   // 996d call 0x8318
    return;   // 9970 ret
  L_9971: ca = ax; cb = 50;   // 9971 cmp ax, 0x32
    if (ca >= cb) goto L_9986;   // 9974 jae 0x9986
    IW(0x2096, 0);   // 9976 mov word ptr [0x2096], 0
    IW(0x2190, 26590);   // 997c mov word ptr [0x2190], 0x67de
    pose8318();   // 9982 call 0x8318
    return;   // 9985 ret
  L_9986: ca = ax; cb = 55;   // 9986 cmp ax, 0x37
    if (ca >= cb) goto L_999b;   // 9989 jae 0x999b
    IW(0x2096, 0);   // 998b mov word ptr [0x2096], 0
    IW(0x2190, 26587);   // 9991 mov word ptr [0x2190], 0x67db
    pose8318();   // 9997 call 0x8318
    return;   // 999a ret
  L_999b: IW(0x2096, 0);   // 999b mov word ptr [0x2096], 0
    IW(0x2190, 26584);   // 99a1 mov word ptr [0x2190], 0x67d8
    pose8318();   // 99a7 call 0x8318
    return;   // 99aa ret
  L_99ab: ca = IR(0x18a3); cb = 3;   // 99ab cmp word ptr [0x18a3], 3
    if (ca == cb) goto L_99b5;   // 99b0 je 0x99b5
    goto L_9a3a;   // 99b2 jmp 0x9a3a
  L_99b5: ax = IR(0x2098);   // 99b5 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 99b8 sub ax, 0x3c
    ca = ax; cb = 25;   // 99bb cmp ax, 0x19
    if (ca < cb) goto L_99d6;   // 99be jb 0x99d6
    IW(0x2096, 0);   // 99c0 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 99c6 mov word ptr [0x2190], 0x191b
    pose8318();   // 99cc call 0x8318
    IW(0x2098, 0);   // 99cf mov word ptr [0x2098], 0
    return;   // 99d5 ret
  L_99d6: ca = ax; cb = 5;   // 99d6 cmp ax, 5
    if (ca >= cb) goto L_99eb;   // 99d9 jae 0x99eb
    IW(0x2096, 0);   // 99db mov word ptr [0x2096], 0
    IW(0x2190, 1316);   // 99e1 mov word ptr [0x2190], 0x524
    pose8318();   // 99e7 call 0x8318
    return;   // 99ea ret
  L_99eb: ca = ax; cb = 10;   // 99eb cmp ax, 0xa
    if (ca >= cb) goto L_9a00;   // 99ee jae 0x9a00
    IW(0x2096, 0);   // 99f0 mov word ptr [0x2096], 0
    IW(0x2190, 1319);   // 99f6 mov word ptr [0x2190], 0x527
    pose8318();   // 99fc call 0x8318
    return;   // 99ff ret
  L_9a00: ca = ax; cb = 15;   // 9a00 cmp ax, 0xf
    if (ca >= cb) goto L_9a15;   // 9a03 jae 0x9a15
    IW(0x2096, 0);   // 9a05 mov word ptr [0x2096], 0
    IW(0x2190, 1322);   // 9a0b mov word ptr [0x2190], 0x52a
    pose8318();   // 9a11 call 0x8318
    return;   // 9a14 ret
  L_9a15: ca = ax; cb = 20;   // 9a15 cmp ax, 0x14
    if (ca >= cb) goto L_9a2a;   // 9a18 jae 0x9a2a
    IW(0x2096, 0);   // 9a1a mov word ptr [0x2096], 0
    IW(0x2190, 1325);   // 9a20 mov word ptr [0x2190], 0x52d
    pose8318();   // 9a26 call 0x8318
    return;   // 9a29 ret
  L_9a2a: IW(0x2096, 0);   // 9a2a mov word ptr [0x2096], 0
    IW(0x2190, 1316);   // 9a30 mov word ptr [0x2190], 0x524
    pose8318();   // 9a36 call 0x8318
    return;   // 9a39 ret
  L_9a3a: ca = IR(0x18a3); cb = 4;   // 9a3a cmp word ptr [0x18a3], 4
    if (ca != cb) goto L_9a9c;   // 9a3f jne 0x9a9c
    ax = IR(0x2098);   // 9a41 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 9a44 sub ax, 0x3c
    ca = ax; cb = 60;   // 9a47 cmp ax, 0x3c
    if (ca < cb) goto L_9a62;   // 9a4a jb 0x9a62
    IW(0x2096, 0);   // 9a4c mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 9a52 mov word ptr [0x2190], 0x191b
    pose8318();   // 9a58 call 0x8318
    IW(0x2098, 0);   // 9a5b mov word ptr [0x2098], 0
    return;   // 9a61 ret
  L_9a62: ca = ax; cb = 5;   // 9a62 cmp ax, 5
    if (ca >= cb) goto L_9a77;   // 9a65 jae 0x9a77
    IW(0x2096, 0);   // 9a67 mov word ptr [0x2096], 0
    IW(0x2190, 1328);   // 9a6d mov word ptr [0x2190], 0x530
    pose8318();   // 9a73 call 0x8318
    return;   // 9a76 ret
  L_9a77: ca = ax; cb = 55;   // 9a77 cmp ax, 0x37
    if (ca >= cb) goto L_9a8c;   // 9a7a jae 0x9a8c
    IW(0x2096, 0);   // 9a7c mov word ptr [0x2096], 0
    IW(0x2190, 1331);   // 9a82 mov word ptr [0x2190], 0x533
    pose8318();   // 9a88 call 0x8318
    return;   // 9a8b ret
  L_9a8c: IW(0x2096, 0);   // 9a8c mov word ptr [0x2096], 0
    IW(0x2190, 1328);   // 9a92 mov word ptr [0x2190], 0x530
    pose8318();   // 9a98 call 0x8318
    return;   // 9a9b ret
  L_9a9c: ca = IR(0x18a3); cb = 5;   // 9a9c cmp word ptr [0x18a3], 5
    if (ca != cb) goto L_9b1a;   // 9aa1 jne 0x9b1a
    ax = IR(0x2098);   // 9aa3 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 9aa6 sub ax, 0x3c
    ca = ax; cb = 100;   // 9aa9 cmp ax, 0x64
    if (ca < cb) goto L_9ac4;   // 9aac jb 0x9ac4
    IW(0x2096, 0);   // 9aae mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 9ab4 mov word ptr [0x2190], 0x191b
    pose8318();   // 9aba call 0x8318
    IW(0x2098, 0);   // 9abd mov word ptr [0x2098], 0
    return;   // 9ac3 ret
  L_9ac4: dx = 0;   // 9ac4 xor dx, dx
    cx = 8;   // 9ac6 mov cx, 8
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 9ac9 div cx
    ca = dx; cb = 2;   // 9acb cmp dx, 2
    if (ca >= cb) goto L_9ae0;   // 9ace jae 0x9ae0
    IW(0x2096, 0);   // 9ad0 mov word ptr [0x2096], 0
    IW(0x2190, 39);   // 9ad6 mov word ptr [0x2190], 0x27
    pose8318();   // 9adc call 0x8318
    return;   // 9adf ret
  L_9ae0: ca = dx; cb = 4;   // 9ae0 cmp dx, 4
    if (ca >= cb) goto L_9af5;   // 9ae3 jae 0x9af5
    IW(0x2096, 0);   // 9ae5 mov word ptr [0x2096], 0
    IW(0x2190, 42);   // 9aeb mov word ptr [0x2190], 0x2a
    pose8318();   // 9af1 call 0x8318
    return;   // 9af4 ret
  L_9af5: ca = dx; cb = 6;   // 9af5 cmp dx, 6
    if (ca >= cb) goto L_9b0a;   // 9af8 jae 0x9b0a
    IW(0x2096, 0);   // 9afa mov word ptr [0x2096], 0
    IW(0x2190, 45);   // 9b00 mov word ptr [0x2190], 0x2d
    pose8318();   // 9b06 call 0x8318
    return;   // 9b09 ret
  L_9b0a: IW(0x2096, 0);   // 9b0a mov word ptr [0x2096], 0
    IW(0x2190, 42);   // 9b10 mov word ptr [0x2190], 0x2a
    pose8318();   // 9b16 call 0x8318
    return;   // 9b19 ret
  L_9b1a: ca = IR(0x18a3); cb = 6;   // 9b1a cmp word ptr [0x18a3], 6
    if (ca != cb) goto L_9b98;   // 9b1f jne 0x9b98
    ax = IR(0x2098);   // 9b21 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 9b24 sub ax, 0x3c
    ca = ax; cb = 100;   // 9b27 cmp ax, 0x64
    if (ca < cb) goto L_9b42;   // 9b2a jb 0x9b42
    IW(0x2096, 0);   // 9b2c mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 9b32 mov word ptr [0x2190], 0x191b
    pose8318();   // 9b38 call 0x8318
    IW(0x2098, 0);   // 9b3b mov word ptr [0x2098], 0
    return;   // 9b41 ret
  L_9b42: dx = 0;   // 9b42 xor dx, dx
    cx = 16;   // 9b44 mov cx, 0x10
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 9b47 div cx
    ca = dx; cb = 4;   // 9b49 cmp dx, 4
    if (ca >= cb) goto L_9b5e;   // 9b4c jae 0x9b5e
    IW(0x2096, 0);   // 9b4e mov word ptr [0x2096], 0
    IW(0x2190, 48);   // 9b54 mov word ptr [0x2190], 0x30
    pose8318();   // 9b5a call 0x8318
    return;   // 9b5d ret
  L_9b5e: ca = dx; cb = 8;   // 9b5e cmp dx, 8
    if (ca >= cb) goto L_9b73;   // 9b61 jae 0x9b73
    IW(0x2096, 0);   // 9b63 mov word ptr [0x2096], 0
    IW(0x2190, 51);   // 9b69 mov word ptr [0x2190], 0x33
    pose8318();   // 9b6f call 0x8318
    return;   // 9b72 ret
  L_9b73: ca = dx; cb = 12;   // 9b73 cmp dx, 0xc
    if (ca >= cb) goto L_9b88;   // 9b76 jae 0x9b88
    IW(0x2096, 0);   // 9b78 mov word ptr [0x2096], 0
    IW(0x2190, 54);   // 9b7e mov word ptr [0x2190], 0x36
    pose8318();   // 9b84 call 0x8318
    return;   // 9b87 ret
  L_9b88: IW(0x2096, 0);   // 9b88 mov word ptr [0x2096], 0
    IW(0x2190, 51);   // 9b8e mov word ptr [0x2190], 0x33
    pose8318();   // 9b94 call 0x8318
    return;   // 9b97 ret
  L_9b98: ax = IR(0x2098);   // 9b98 mov ax, word ptr [0x2098]
    ax = (uint16_t)(ax - 60);   // 9b9b sub ax, 0x3c
    ca = ax; cb = 100;   // 9b9e cmp ax, 0x64
    if (ca < cb) goto L_9bb9;   // 9ba1 jb 0x9bb9
    IW(0x2096, 0);   // 9ba3 mov word ptr [0x2096], 0
    IW(0x2190, 6427);   // 9ba9 mov word ptr [0x2190], 0x191b
    pose8318();   // 9baf call 0x8318
    IW(0x2098, 0);   // 9bb2 mov word ptr [0x2098], 0
    return;   // 9bb8 ret
  L_9bb9: dx = 0;   // 9bb9 xor dx, dx
    cx = 8;   // 9bbb mov cx, 8
    { uint32_t n = ((uint32_t)dx << 16) | ax; ax = (uint16_t)(n / cx); dx = (uint16_t)(n % cx); }   // 9bbe div cx
    ca = dx; cb = 2;   // 9bc0 cmp dx, 2
    if (ca >= cb) goto L_9bd5;   // 9bc3 jae 0x9bd5
    IW(0x2096, 0);   // 9bc5 mov word ptr [0x2096], 0
    IW(0x2190, 2599);   // 9bcb mov word ptr [0x2190], 0xa27
    pose8318();   // 9bd1 call 0x8318
    return;   // 9bd4 ret
  L_9bd5: ca = dx; cb = 4;   // 9bd5 cmp dx, 4
    if (ca >= cb) goto L_9bea;   // 9bd8 jae 0x9bea
    IW(0x2096, 0);   // 9bda mov word ptr [0x2096], 0
    IW(0x2190, 2602);   // 9be0 mov word ptr [0x2190], 0xa2a
    pose8318();   // 9be6 call 0x8318
    return;   // 9be9 ret
  L_9bea: ca = dx; cb = 6;   // 9bea cmp dx, 6
    if (ca >= cb) goto L_9bff;   // 9bed jae 0x9bff
    IW(0x2096, 0);   // 9bef mov word ptr [0x2096], 0
    IW(0x2190, 2605);   // 9bf5 mov word ptr [0x2190], 0xa2d
    pose8318();   // 9bfb call 0x8318
    return;   // 9bfe ret
  L_9bff: IW(0x2096, 0);   // 9bff mov word ptr [0x2096], 0
    IW(0x2190, 2602);   // 9c05 mov word ptr [0x2190], 0xa2a
    pose8318();   // 9c0b call 0x8318
    return;   // 9c0e ret
}
