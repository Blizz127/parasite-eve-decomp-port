/* room_m0318i (PE.IMG room m0318i chunk 2, VRAM 0x8018EFE8) - func_80192ED4, blob offset 0x3EEC, 0x398 bytes. Profile era_o2_g0 (default).
 * Effect callback (mode a0, record a1, parameter block a2); behaviour from the NON_MATCHING C
 * (src/nonmatching/overlays/room_m0318i/func_80192ED4.c, e21 differential). No GTE ops.
 * Levers: switch(mode) with `break` into one shared `return 0`; a1/a2 pinned $17/$16 behind an empty "=r"/"0" asm (keeps a1 in
 * $s1 and a2 in $s0 whatever the local count); mode 0 loads D_8009D20C before the W(a1,8) store; separate locals per
 * division/accumulate use (a shared `v` lands in a callee-saved register); (W + 0x8AA) + rand with the RNG call first;
 * mode 2: the c / 8 is spelled `t8 = c; if (t8 < 0) t8 += 7; ... >> 3` and the three func_800CF3AC argument values are held in
 * empty-asm locals so the argument setup precedes the W(a1,0xC) store; the D_800F336x draw-state shorts are volatile (store
 * order), D_800E11FA is a volatile read taken first and an `asm volatile("" ::: "memory")` after the table read keeps the
 * 0x336C store behind it. */
#define H(o, x) (*(unsigned short *)((char *)(o) + (x)))
#define SH(o, x) (*(short *)((char *)(o) + (x)))
#define W(o, x) (*(int *)((char *)(o) + (x)))

extern unsigned char *D_8009D20C;
extern unsigned char *D_8009D254;
extern unsigned char *D_800F33E0;
extern int D_800E27EC;
extern volatile unsigned short D_800E11FA;
extern unsigned short D_800E2850[];
extern volatile short D_800F3368;
extern volatile short D_800F336A;
extern volatile short D_800F336C;
extern volatile short D_800F336E;
extern volatile unsigned short D_800F3370;
extern volatile short D_800F3372;
extern volatile short D_800F3374;
extern volatile short D_800F3376;
extern volatile short D_800F3378;
extern char D_8018F1CC[];
extern unsigned char D_801994BC[];
extern unsigned char func_80192DA0[];

extern int func_80071A54();
extern int func_80071A74();
extern int func_80077CF4();
extern int func_80077DC4();
extern int func_800CE560();
extern unsigned char *func_800CE610();
extern void func_800CE870();
extern void func_800CF3AC();
extern void func_800D0728();

int func_80192ED4(int mode, unsigned char *a1_, unsigned char *a2_)
{
    register unsigned char *a1 asm("$17") = a1_;
    register unsigned char *a2 asm("$16") = a2_;
    unsigned char *p, *sentinel, *s;
    unsigned int jj;
    unsigned char *pc, *pa0;
    int pe, t8;
    int key0, key1, v, v1, v2, v3, v4, c, t0;
    /* one frame, as retail's sp+0x30..0x47: colour (+0), position (+8), angle (+16) */
    struct { unsigned char col[8]; unsigned short pos[4]; short ang[4]; } f;

    __asm__("" : "=r"(a1), "=r"(a2) : "0"(a1), "1"(a2));
    switch (mode) {
    case 0:
        t0 = func_80071A54();
        p = D_8009D20C;
        W(a1, 8) = t0;
        W(a1, 0xC) = 0;
        key0 = W(a2, 0);
        key1 = W(a2, 4);
        if (p != 0) {
            sentinel = D_8009D254;
            do {
                if (p != sentinel && W(p, 0) != 0 && W(*(unsigned char **)p, 0x10) > 0
                    && p[0xD] == key0 && p[0xC] == key1) {
                    func_800CE870(p, 0, a1);
                    goto found;
                }
                p = *(unsigned char **)(p + 4);
            } while (p != 0);
        }
        func_80071A74(D_8018F1CC, key0, key1);
    found:
        return func_800CE560(W(D_800F33E0, 8), 8, 0x18, func_80192DA0);
    case 1:
        if (D_800E27EC < 0x33) {
            s = func_800CE610(W(D_800F33E0, 8));
            if (s != 0) {
                v1 = func_80077DC4(W(a1, 8)) * W(a1, 0xC);
                SH(s, 0) = H(a1, 0) + (v1 / 4096);
                v2 = func_80077CF4(W(a1, 8)) * W(a1, 0xC);
                SH(s, 4) = H(a1, 4) + (v2 / 4096);
                SH(s, 2) = H(a1, 2);
                SH(s, 6) = func_80071A54() & 3;
                v3 = func_80071A54() & 0x1F;
                v4 = W(a1, 8) + 0x8AA;
                W(a1, 8) = v4 + v3;
            }
        }
        if (D_800E27EC >= 0x4A)
            return 1;
        break;
    case 2:
        D_800F3374 = 8;
        if (D_800E27EC < 0x33) {
            f.pos[0] = H(a1, 0);
            f.pos[1] = H(a1, 2);
            f.pos[2] = H(a1, 4);
            f.ang[0] = 0x400;
            f.ang[1] = 0;
            f.ang[2] = D_800E27EC << 5;
            f.ang[3] = 1;
            c = func_80077CF4((D_800E27EC << 10) / 50);
            t8 = c;
            if (t8 < 0)
                t8 += 7;
            pa0 = D_801994BC;
            __asm__("" : "=r"(pa0) : "0"(pa0));
            pc = f.col;
            __asm__("" : "=r"(pc) : "0"(pc));
            pe = D_800E27EC;
            __asm__("" : "=r"(pe) : "0"(pe));
            W(a1, 0xC) = t8 >> 3;
            func_800CF3AC(pa0, pc, pe);
            func_800D0728(f.pos, 0x15E, 0x1F4, 0x14, f.ang, c, c, 0, f.col, 0x80, 1);
        }
        jj = D_800E11FA;
        D_800F3368 = 0x20;
        D_800F336A = 2;
        D_800F3376 = 0x20;
        D_800F3378 = 0x20;
        v = D_800E2850[jj];
        __asm__ volatile("" : : : "memory");
        D_800F336C = 3;
        D_800F336E = 1;
        D_800F3372 = 0;
        D_800F3374 = 4;
        D_800F3370 = v;
        break;
    default:
        break;
    }
    return 0;
}
