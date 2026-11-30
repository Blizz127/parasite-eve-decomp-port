/* room_m0429i — func_80192878, blob offset 0x3890, 0x298 bytes. Profile era_o2_g0 (default), LINK_EXACT.
 * Per-frame effect-object step: copies the argument block into the D_8009D254
 * player record, then dispatches on the mode byte s0+0xE (0xC no-op, 0xD / 0x10
 * timed, others tear down). Behaviour from src/nonmatching/overlays/room_m0429i/
 * func_80192878.c (e21 differential); structure/levers found by matching: switch
 * with case 0x10 first, 16-byte struct copies, rec2 reused as the dispatch pointer,
 * int t1/t3 + short a1/a3 copies, per-arm pointer locals. */
#define SH(o, x) (*(short *)((char *)(o) + (x)))
#define USH(o, x) (*(unsigned short *)((char *)(o) + (x)))
#define W(o, x) (*(int *)((char *)(o) + (x)))
#define UB(o, x) (*(unsigned char *)((char *)(o) + (x)))

typedef struct { int a, b, c, d; } Q;
extern unsigned char *D_8009D254;

extern int func_80020CE4();
extern void func_80192B10();
extern int func_80192BFC();

void func_80192878(unsigned char *a0)
{
    unsigned char *s0 = *(unsigned char **)(a0 + 8);
    unsigned char *s2 = a0 + 0xC;
    unsigned char *rec, *rec2;
    unsigned char *p;
    short a1, a3;
    int t1, t3;
    int v;

    rec = D_8009D254;
    *(Q *)(rec + 0x1E8) = *(Q *)(a0 + 0x1C);
    *(Q *)(rec + 0x1F8) = *(Q *)(a0 + 0x2C);
    rec2 = D_8009D254;
    t1 = USH(s0, 0x16);
    a1 = t1;
    t3 = USH(s0, 0x1A);
    a3 = t3;
    W(rec2, 0x28) = W(a0, 0x3C);
    W(rec2, 0x30) = W(a0, 0x40);

    rec2 = *(unsigned char **)rec2;
    if (rec2 == 0 || SH(rec2, 0xC) <= 0) {
        func_80192B10(s0, s2);
        func_80192BFC(a0);
        return;
    }

    switch (UB(s0, 0xE)) {
    case 0x10:
        if ((short)t1 >= 0xB && (short)t3 < 0xB) {
            W(s0, 0x14) = 0x280000;
            return;
        }
        if (a1 < UB(s0, 0xF) - 1)
            return;
        {
            unsigned char *p1 = *(unsigned char **)(s2 + 4);
            W(p1, 0) = 2;
        }
        return;
    case 0xD:
        {
            unsigned char *p2 = *(unsigned char **)s0;
            if (p2 != 0) {
                unsigned char *q = *(unsigned char **)(p2 + 0x18);
                if (UB(q, 0) == 1)
                    UB(q, 0) = 2;
            }
        }
        if (a3 < 0x12 && a1 >= 0x12) {
            func_80020CE4();
            func_80192B10(s0, s2);
            return;
        }
        if (a3 < 3 && a1 >= 3) {
            unsigned char *p3 = *(unsigned char **)D_8009D254;
            if (p3 != 0 && SH(p3, 0xC) > 0) {
                unsigned char *p4;
                W(p3, 0x4C) = W(p3, 0x4C) | 0x4000;
                p4 = *(unsigned char **)s0;
                if (p4 != 0)
                    W(p4, 0) = W(p4, 0) | 0x80000000;
            }
            return;
        }
        if (a1 < UB(s0, 0xF) - 1)
            return;
        {
            unsigned char *p5 = *(unsigned char **)s0;
            if (p5 != 0)
                UB(*(unsigned char **)(p5 + 0x18), 0) = 4;
        }
        func_80192BFC(a0);
        return;
    case 0xC:
        return;
    default:
        break;
    }
    func_80020CE4();
    func_80192B10(s0, s2);
    func_80192BFC(a0);
}
