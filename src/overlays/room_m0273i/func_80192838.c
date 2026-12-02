/* room_m0273i — func_80192838, blob offset 0x3850, 0x3C8 bytes. Flags -O2 -G0;
 * LINK_EXACT at the target VMA.
 * Room state update: player coords / state struct copy, mode switch 8/9/16 triggers. */

typedef struct { int w[8]; } S32;

extern unsigned char *D_8009D254;
extern short D_800942EC;

extern void func_80020CE4(void);
extern void func_80192C00(unsigned char *a0, unsigned char *a1);
extern void func_80192D8C(unsigned char *a0);

#define B(o, x) (*(unsigned char *)((char *)(o) + (x)))
#define H(o, x) (*(unsigned short *)((char *)(o) + (x)))
#define W(o, x) (*(int *)((char *)(o) + (x)))
#define P(o, x) (*(unsigned char **)((char *)(o) + (x)))

void func_80192838(unsigned char *a0)
{
    unsigned char *s0;
    unsigned char *s3;
    unsigned short s1;
    unsigned short s4;

    s0 = P(a0, 8);
    *(S32 *)(D_8009D254 + 0x1E8) = *(S32 *)(a0 + 0x1C);
    s1 = H(s0, 0x16);
    s4 = H(s0, 0x1A);
    W(D_8009D254, 0x28) = W(a0, 0x40);
    W(D_8009D254, 0x30) = W(a0, 0x44);

    s3 = a0 + 0xC;
    if (B(a0, 0x4A) == 0) {
        if (P(D_8009D254, 0) == 0 || *(short *)(P(D_8009D254, 0) + 0xC) <= 0) {
            func_80192C00(s0, s3);
            H(a0, 0x14) = 0;
            B(a0, 0x4A) = 1;
        }
    }

    switch (B(s0, 0xE)) {
    case 0x10:
        if ((short)s1 >= 0x21 && (short)s4 < 0x21) {
            W(s0, 0x14) = 0x3D0000;
        } else if ((short)s1 >= (int)B(s0, 0xF) - 1) {
            *(int *)P(s3, 4) = 2;
        }
        break;

    case 9:
        if ((short)s4 < 0x18 && (short)s1 >= 0x18) {
            if (*(short *)(s3 + 8) > 0) {
                W(s0, 0x14) = 0;
                *(unsigned short *)(s3 + 8) -= 1;
            }
        } else if ((short)s4 <= 0 && (short)s1 > 0) {
            *(char *)(*(char **)(*(char **)s0 + 0x18) + 1) = B(s3, 0x40);
        } else if ((short)s4 < 0x22 && (short)s1 >= 0x22) {
            W(s3, 0x30) = ((int)(D_800942EC << 16) - W(s0, 0x2C)) / 16;
            *(unsigned short *)(s3 + 0x3C) = 0x10;
        } else if ((short)s4 < 0x32 && (short)s1 >= 0x32) {
            if (B(s3, 0x3E) == 0) {
                func_80020CE4();
                func_80192C00(s0, s3);
            }
        } else if ((short)s4 < 3 && (short)s1 >= 3) {
            unsigned char *v = P(D_8009D254, 0);
            if (v != 0 && *(short *)(v + 0xC) > 0) {
                W(v, 0x4C) |= 0x4000;
                if (P(s0, 0) != 0) {
                    *(unsigned int *)P(s0, 0) |= 0x80000000;
                }
            }
        } else if ((short)s1 >= (int)B(s0, 0xF) - 1) {
            if (P(s0, 0) != 0) {
                *(char *)P(P(s0, 0), 0x18) = 4;
            }
            func_80192D8C(a0);
        }

        if (*(short *)(s3 + 0x3C) != 0) {
            W(s0, 0x2C) += W(s3, 0x30);
            *(unsigned short *)(s3 + 0x3C) -= 1;
        }
        break;

    case 8:
        if ((short)s1 <= 0) {
            if (P(s0, 0) != 0) {
                *(char *)P(P(s0, 0), 0x18) = 2;
            }
        }
        break;

    default:
        func_80192D8C(a0);
        break;
    }
}
