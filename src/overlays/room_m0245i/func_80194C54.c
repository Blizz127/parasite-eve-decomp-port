/* room_m0245i (PE.IMG room m0245i chunk 2, VRAM 0x8018EFE8)
 * func_80194C54 — blob offset 0x5C6C, 0x2A0 bytes. Default profile era_o2_g0.
 * Particle callback (cmd in a0, particle in a1). cmd 1 steps the particle
 * (+vx, +vy, z += 0x18) and ends it after 0x10 frames; cmd 2 loads the GTE
 * rotation/translation from D_800BCFA4[0] and draws a func_800D2370 sprite and a
 * func_800CEE20 glow, both with the D_800E1204[D_800F336C] texture word (+4 for
 * entry 4 while D_800F3428 is set).
 * inline GTE/asm: uses Psy-Q inline_c.h-shaped GTE (COP2) asm macros — count separately
 * from plain C.
 * Twin of func_801933EC (sprite arg 0x64 instead of 0x6E, data table D_80195B68).
 * Levers: x then y update order; `break` (shared return 0) after the cmd-1 test; the
 * D_800E27EC parity term is computed into its own local before the GTE loads (lands in $s2).
 * Hand-written in this repo from the retail disassembly (khasinski's vendored tree has
 * this body as asm only). */

#define gte_SetRotMatrix(r0) __asm__ volatile ( \
    "lw $12,0(%0)\n\tlw $13,4(%0)\n\tctc2 $12,$0\n\tctc2 $13,$1\n\t" \
    "lw $12,8(%0)\n\tlw $13,12(%0)\n\tlw $14,16(%0)\n\t" \
    "ctc2 $12,$2\n\tctc2 $13,$3\n\tctc2 $14,$4" : : "r"(r0) : "$12", "$13", "$14")
#define gte_SetTransMatrix(r0) __asm__ volatile ( \
    "lw $12,20(%0)\n\tlw $13,24(%0)\n\tctc2 $12,$5\n\tlw $14,28(%0)\n\t" \
    "ctc2 $13,$6\n\tctc2 $14,$7" : : "r"(r0) : "$12", "$13", "$14")
typedef struct { short m[3][3]; int t[3]; } MATRIX;
typedef struct { char c[4]; } Col;
typedef struct {
    unsigned short x, y, z, w6, w8, f, vx, vy;
} Particle;

extern MATRIX *D_800BCFA4[];
extern int D_800E27EC;
extern unsigned short D_800E1204[];
extern unsigned short D_800F336C;
extern short D_800F336A;
extern int D_800F3428;
extern Col D_8018F1DC;
extern char D_80195B68[];
extern int func_80077AA4();
extern int func_80077DC4();
extern void func_800D2370();
extern void func_800CEE20();

int func_80194C54(int cmd, Particle *p)
{
    Col col;
    int s1;
    int t;
    int c;

    col = D_8018F1DC;
    switch (cmd) {
    case 1:
        p->f += 1;
        p->x += p->vx;
        p->y += p->vy;
        p->z += 0x18;
        if ((short)p->f >= 0x10)
            return 1;
        break;
    case 2:
        s1 = func_80077DC4((short)p->f << 6) / 32;
        func_80077DC4((short)p->f << 6);
        c = (D_800E27EC & 1) << 7;
        gte_SetRotMatrix(D_800BCFA4[0]);
        gte_SetTransMatrix(D_800BCFA4[0]);
        t = D_800E1204[D_800F336C];
        if (D_800F336C == 4 && D_800F3428 != 0)
            t += 4;
        func_800D2370(D_80195B68, p, 0x1FE, 0x64, c, 0, 0x80, 0x20,
                      func_80077AA4(0x10, t) & 0xFFFF, &col, &col, (short)s1, 1);
        t = D_800E1204[D_800F336C];
        if (D_800F336C == 4 && D_800F3428 != 0)
            t += 4;
        func_800CEE20(D_80195B68, 0, 0x1000, 0x1000,
                      D_800F336A * ((short)p->f / 2) + 0x90,
                      func_80077AA4(0x40, t) & 0xFFFF, 1, s1 / 2, 0);
        break;
    default:
        return 0;
    }
    return 0;
}
