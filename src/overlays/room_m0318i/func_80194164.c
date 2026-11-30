/* room_m0318i (PE.IMG room m0318i chunk 2, VRAM 0x8018EFE8) - func_80194164, blob offset 0x517C, 0x384 bytes. Profile era_o2_g0 (default).
 * Effect-object callback taking (mode, a1 = base position vector); behaviour from the NON_MATCHING C
 * (src/nonmatching/overlays/room_m0318i/func_80194164.c, e21 differential). No GTE ops.
 * Levers: switch(mode) with `break` into one shared `return 0` and `return func_800CE560(...)` in mode 0;
 * `bp = &D_800B0E64` pointer local (kept in $s0) with a plain `*(int *)bp` first argument and a volatile second read
 * so the null test is not CSE'd; D_800F32D0 loaded once into a local `fp` in mode 1 (no reload after the q store);
 * mode 2: D_800E11EA is a volatile read taken first, the D_800F336x draw-state shorts are volatile so the stores keep
 * their source order, and an `asm volatile("" ::: "memory")` after the table read keeps the 0x336C store behind it. */
typedef struct { short x, y, z, w; } GteShortVector;

#define SH(o, x) (*(short *)((char *)(o) + (x)))

extern unsigned int **D_8009D254;
extern unsigned char *D_800E2368;
extern unsigned int ***D_800F32D0;
extern unsigned int *D_800F33E0;
extern int D_800B0E64;
extern int D_800E27EC;
extern volatile unsigned short D_800E11EA;
extern unsigned short D_800E2850[];
extern volatile short D_800F3368;
extern volatile short D_800F336A;
extern volatile short D_800F336C;
extern volatile short D_800F336E;
extern volatile short D_800F3370;
extern volatile short D_800F3372;
extern volatile short D_800F3374;
extern volatile short D_800F3376;
extern volatile short D_800F3378;
extern unsigned char func_80193FC4[];

extern int func_800CE870();
extern int func_800D3FD8();
extern int func_8006DF50();
extern int func_800CE560();
extern int func_80020D50();
extern int func_80020DD0();
extern int func_80071A54();
extern short *func_800CE610();

int func_80194164(int mode, unsigned short *a1)
{
    short *s0;
    unsigned char *p;
    unsigned int *q;
    unsigned int *r;
    int tmp;
    int *bp;
    unsigned int jj;
    unsigned int ***fp;
    int frame;

    switch (mode) {
    case 0:
        func_800CE870(D_8009D254, 0, a1);
        if (D_800E2368[0xD] != 0) {
            if (D_800F32D0[2] != 0) {
                if (D_800F32D0[2][0] != 0) {
                    p = *(unsigned char **)((char *)D_800F32D0[2][0] + 0x18);
                    if (*p == 1)
                        *p = 2;
                }
            }
        }
        bp = &D_800B0E64;
        if (*bp != 0) {
            int c7 = 0x7F;
            tmp = func_800D3FD8();
            func_8006DF50(*(int *)bp, 0x5F1, tmp, 0x80, c7);
            if (*bp != 0)
                func_8006DF50(*(volatile int *)bp, 0x5F2, 0x80, 0x80, c7);
        }
        return func_800CE560(D_800F33E0[2], 8, 0x14, func_80193FC4);
    case 1:
        if (D_800E27EC < 0x27)
            func_80020D50();
        if (D_800E27EC < 0x15) {
            s0 = func_800CE610(D_800F33E0[2]);
            if (s0 != 0) {
                tmp = func_80071A54();
                s0[0] = a1[0] + (tmp & 0x1FF) - 0x100;
                tmp = func_80071A54();
                s0[1] = a1[1] + (tmp & 0x1FF) - 0x100;
                tmp = func_80071A54();
                s0[2] = a1[2] + (tmp & 0x1FF) - 0x100;
            }
        }
        frame = D_800E27EC;
        if (frame == 0x27) {
            func_80020DD0();
            frame = D_800E27EC;
        }
        if (frame == 0x28) {
            if (D_800E2368[0xD] != 0) {
                fp = D_800F32D0;
                if ((fp[2][0][0] & 0x3F000000) == 0x01000000) {
                    q = D_8009D254[0];
                    q[0x4C / 4] |= 0x4000;
                    r = fp[2][0];
                    r[0] = (r[0] & 0xC0FFFFFF) | 0x19000000;
                    r = fp[2][0];
                    r[0] |= 0x80000000;
                }
            }
        }
        if (D_800E27EC >= 0x35)
            return 1;
        break;
    case 2:
        jj = D_800E11EA;
        D_800F3368 = 0x20;
        D_800F336A = 2;
        D_800F3376 = 0x20;
        D_800F3378 = 0x20;
        tmp = D_800E2850[jj];
        __asm__ volatile("" : : : "memory");
        D_800F336C = 3;
        D_800F336E = 0;
        D_800F3372 = 0;
        D_800F3374 = 0x10;
        D_800F3370 = tmp;
        break;
    default:
        break;
    }
    return 0;
}
