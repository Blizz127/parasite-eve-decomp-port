/* room_m0318i (PE.IMG room m0318i chunk 2, VRAM 0x8018EFE8) - func_80193638, blob offset 0x4650, 0x374 bytes. Profile era_o2_g0 (default).
 * Handler on mode a0 with state block a1: mode 0 init (func_800CE560 registers func_8019326C), mode 1 frame step,
 * mode 2 copies three halfwords. Behaviour from the NON_MATCHING C (src/nonmatching/overlays/room_m0318i/func_80193638.c,
 * e21 differential). No GTE ops.
 * Levers: switch(mode) with `break` into one shared `return 0` (no xori boolean); mode-0 `return func_800CE560(...)`;
 * a1 pinned $16 (the empty "=r"/"0" asm gives it a real second set, so cc1 keeps a1 in $s0 and reuses it for bp);
 * `bp = &D_800B0E64` pointer local (`lui/addiu s0`) behind a do {} while (0) scheduling barrier, the second argument read is
 * a volatile load so it is not CSE'd with the null test; c7 = 0x7F pinned $17 inside the if (stays in $s1 across both
 * calls); the p->q->flag walk reuses one pointer (`q = *q`); loads of D_8009D254 and W(a1,8) ordered before the stores;
 * `u = W - 0x555; W = u - (t & 0xFF)` stops cc1 reassociating the constants. */
typedef struct { unsigned char pad[8]; unsigned int **f8; } Root;

#define H(o, x) (*(unsigned short *)((char *)(o) + (x)))
#define SH(o, x) (*(short *)((char *)(o) + (x)))
#define W(o, x) (*(int *)((char *)(o) + (x)))

extern unsigned short D_800942EC;
extern int **D_8009D254;
extern int D_800B0E64;
extern unsigned char *D_800E2368;
extern int D_800E27EC;
extern Root *D_800F32D0;
extern int D_800F32D8;
extern Root *D_800F33E0;
extern unsigned short D_80199904;
extern unsigned short D_80199906;
extern unsigned short D_80199908;

extern int func_80020D50();
extern int func_80020DD0();
extern int func_8006DF50();
extern int func_80071A54();
extern int func_800C6D5C();
extern int func_800CE560();
extern void *func_800CE610();
extern int func_800CE870();
extern int func_800D3FD8();
extern unsigned char func_8019326C[];

int func_80193638(int mode, unsigned char *a1_)
{
    register unsigned char *a1 asm("$16") = a1_;
    int t, u;
    void *p;
    unsigned int *w;
    unsigned char *flag;
    int *bp;
    int **p9;

    __asm__("" : "=r"(a1) : "0"(a1));
    switch (mode) {
    case 0:
        t = func_80071A54();
        p9 = D_8009D254;
        W(a1, 8) = t;
        func_800CE870(p9, 1, a1);
        H(a1, 2) = D_800942EC;
        do { } while (0);
        bp = &D_800B0E64;
        if (*bp != 0) {
            register int c7 asm("$17") = 0x7F;
            t = func_800D3FD8();
            func_8006DF50(*(int *)bp, 0x5EF, t, 0x80, c7);
            if (*bp != 0)
                func_8006DF50(*(volatile int *)bp, 0x5F0, 0x80, 0x80, c7);
        }
        if (D_800E2368[0xD] != 0) {
            unsigned int **q = D_800F32D0->f8;
            if (q != 0) {
                q = (unsigned int **)*q;
                if (q != 0) {
                    flag = *(unsigned char **)((char *)q + 0x18);
                    if (*flag == 1)
                        *flag = 2;
                }
            }
        }
        func_800C6D5C(D_800F32D8, 0, 0);
        return func_800CE560(D_800F33E0->f8, 0x10, 0x18, func_8019326C);
    case 1:
        if (D_800E27EC < 0x2B)
            func_80020D50();
        if (D_800E27EC < 0x28 && D_800E27EC == (D_800E27EC / 6) * 6) {
            p = func_800CE610(D_800F33E0->f8);
            if (p != 0) {
                SH(p, 0xA) = W(a1, 8);
                SH(p, 6) = 0;
                SH(p, 0xC) = 0;
                t = func_80071A54();
                u = W(a1, 8) - 0x555;
                W(a1, 8) = u - (t & 0xFF);
            }
        }
        t = D_800E27EC;
        if (t == 0x2B) {
            func_80020DD0();
            t = D_800E27EC;
        }
        if (t == 0x2C && D_800E2368[0xD] != 0 &&
            (**D_800F32D0->f8 & 0x3F000000) == 0x01000000) {
            Root *r = D_800F32D0;
            p = *D_8009D254;
            W(p, 0x4C) = W(p, 0x4C) | 0x4000;
            w = *r->f8;
            *w = (*w & 0xC0FFFFFF) | 0x19000000;
            w = *r->f8;
            *w = *w | 0x80000000;
        }
        if (D_800E27EC >= 0x40)
            return 1;
        break;
    case 2:
        D_80199904 = H(a1, 0);
        D_80199906 = H(a1, 2);
        D_80199908 = H(a1, 4);
        break;
    default:
        break;
    }
    return 0;
}
