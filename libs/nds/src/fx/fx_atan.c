#include <nitro/internal.h>

fx32 FX_Div(fx32 num, fx32 den); // 0x01ff8000 (itcm)
// atan(k / 128), k = 0..128, in radians (12-bit fraction)
const s16 FX_AtanTable_[130] = {0,     0x20,  0x40,  0x60,  0x80,  0xa0,  0xc0,  0xe0,  0x100, 0x120, 0x13f, 0x15f, 0x17f,
                             0x19f, 0x1be, 0x1de, 0x1fd, 0x21d, 0x23c, 0x25c, 0x27b, 0x29a, 0x2b9, 0x2d8, 0x2f7, 0x316,
                             0x335, 0x354, 0x372, 0x391, 0x3af, 0x3cd, 0x3eb, 0x409, 0x427, 0x445, 0x463, 0x481, 0x49e,
                             0x4bb, 0x4d9, 0x4f6, 0x513, 0x52f, 0x54c, 0x569, 0x585, 0x5a1, 0x5be, 0x5da, 0x5f5, 0x611,
                             0x62d, 0x648, 0x663, 0x67e, 0x699, 0x6b4, 0x6cf, 0x6e9, 0x703, 0x71e, 0x738, 0x751, 0x76b,
                             0x785, 0x79e, 0x7b7, 0x7d0, 0x7e9, 0x802, 0x81a, 0x833, 0x84b, 0x863, 0x87b, 0x893, 0x8aa,
                             0x8c2, 0x8d9, 0x8f0, 0x907, 0x91e, 0x934, 0x94b, 0x961, 0x977, 0x98d, 0x9a3, 0x9b9, 0x9ce,
                             0x9e3, 0x9f9, 0xa0e, 0xa23, 0xa37, 0xa4c, 0xa60, 0xa74, 0xa89, 0xa9c, 0xab0, 0xac4, 0xad7,
                             0xaeb, 0xafe, 0xb11, 0xb24, 0xb37, 0xb49, 0xb5c, 0xb6e, 0xb80, 0xb92, 0xba4, 0xbb6, 0xbc8,
                             0xbd9, 0xbeb, 0xbfc, 0xc0d, 0xc1e, 0xc2f, 0xc3f, 0xc50, 0xc60, 0xc71, 0xc81, 0xc91};

// atan(k / 128) as an angle index
const s16 FX_AtanIdxTable_[130] = {
    0,    81,   163,  244,  326,  407,  489,  570,  651,  732,  813,  894,  975,  1056, 1136, 1217, 1297, 1377, 1457,
    1537, 1617, 1696, 1775, 1854, 1933, 2012, 2090, 2168, 2246, 2324, 2401, 2478, 2555, 2632, 2708, 2784, 2860, 2935,
    3010, 3085, 3159, 3233, 3307, 3380, 3453, 3526, 3599, 3670, 3742, 3813, 3884, 3955, 4025, 4095, 4164, 4233, 4302,
    4370, 4438, 4505, 4572, 4639, 4705, 4771, 4836, 4901, 4966, 5030, 5094, 5157, 5220, 5282, 5344, 5406, 5467, 5528,
    5589, 5649, 5708, 5768, 5826, 5885, 5943, 6000, 6058, 6114, 6171, 6227, 6282, 6337, 6392, 6446, 6500, 6554, 6607,
    6660, 6712, 6764, 6815, 6867, 6917, 6968, 7018, 7068, 7117, 7166, 7214, 7262, 7310, 7358, 7405, 7451, 7498, 7544,
    7589, 7635, 7679, 7724, 7768, 7812, 7856, 7899, 7942, 7984, 8026, 8068, 8110, 8151, 8192,
};

s16 FX_Atan2(fx32 y, fx32 x) {
    fx32 a;
    fx32 b;
    int base;
    int add;
    if (y > 0) {
        if (x > 0) {
            if (x > y) {
                a = y;
                b = x;
                base = 0;
                add = 1;
            } else if (x < y) {
                a = x;
                b = y;
                base = 0x1922;
                add = 0;
            } else {
                return 0xc91;
            }
        } else if (x < 0) {
            x = -x;
            if (x < y) {
                a = x;
                b = y;
                base = 0x1922;
                add = 1;
            } else if (x > y) {
                a = y;
                b = x;
                base = 0x3244;
                add = 0;
            } else {
                return 0x25b3;
            }
        } else {
            return 0x1922;
        }
    } else if (y < 0) {
        y = -y;
        if (x < 0) {
            x = -x;
            if (x > y) {
                a = y;
                b = x;
                base = -0x3244;
                add = 1;
            } else if (x < y) {
                a = x;
                b = y;
                base = -0x1922;
                add = 0;
            } else {
                return -0x25b3;
            }
        } else if (x > 0) {
            if (x < y) {
                a = x;
                b = y;
                base = -0x1922;
                add = 1;
            } else if (x > y) {
                a = y;
                b = x;
                base = 0;
                add = 0;
            } else {
                return -0xc91;
            }
        } else {
            return -0x1922;
        }
    } else {
        if (x >= 0) {
            return 0;
        }
        return 0x3244;
    }
    if (b == 0) {
        return 0;
    }
    if (add) {
        return (s16) (base + FX_AtanTable_[FX_Div(a, b) >> 5]);
    }
    return (s16) (base - FX_AtanTable_[FX_Div(a, b) >> 5]);
}

u16 FX_Atan2Idx(fx32 y, fx32 x) {
    fx32 a;
    fx32 b;
    int base;
    int add;
    if (y > 0) {
        if (x > 0) {
            if (x > y) {
                a = y;
                b = x;
                base = 0;
                add = 1;
            } else if (x < y) {
                a = x;
                b = y;
                base = 0x4000;
                add = 0;
            } else {
                return 0x2000;
            }
        } else if (x < 0) {
            x = -x;
            if (x < y) {
                a = x;
                b = y;
                base = 0x4000;
                add = 1;
            } else if (x > y) {
                a = y;
                b = x;
                base = 0x8000;
                add = 0;
            } else {
                return 0x6000;
            }
        } else {
            return 0x4000;
        }
    } else if (y < 0) {
        y = -y;
        if (x < 0) {
            x = -x;
            if (x > y) {
                a = y;
                b = x;
                base = -0x8000;
                add = 1;
            } else if (x < y) {
                a = x;
                b = y;
                base = -0x4000;
                add = 0;
            } else {
                return 0xa000;
            }
        } else if (x > 0) {
            if (x < y) {
                a = x;
                b = y;
                base = -0x4000;
                add = 1;
            } else if (x > y) {
                a = y;
                b = x;
                base = 0;
                add = 0;
            } else {
                return 0xe000;
            }
        } else {
            return 0xc000;
        }
    } else {
        if (x >= 0) {
            return 0;
        }
        return 0x8000;
    }
    if (b == 0) {
        return 0;
    }
    if (add) {
        return (u16) (base + FX_AtanIdxTable_[FX_Div(a, b) >> 5]);
    }
    return (u16) (base - FX_AtanIdxTable_[FX_Div(a, b) >> 5]);
}
