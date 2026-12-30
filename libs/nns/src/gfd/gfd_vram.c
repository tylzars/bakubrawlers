// NitroSystem G3d / Gfd: last texture SRT builder, default VRAM key hooks, frame texture VRAM manager.
 // 0x02035c68-0x020360c4
#include <nnsys/private/nns_g3d.h>
#define P32(p, o) (*(s32 *) ((u8 *) (p) + (o)))
extern void SendFifoCommand(u32 cmd, const void *params, u32 count);
u16 data_022115d8;

static inline s32 FxMul(s32 a, s32 b) {
    return (s32) (((long long) a * b) >> 12);
}

typedef void (*MtxSampleFn5860)(s32 *out, u8 *p);
extern MtxSampleFn5860 data_020a5860[8];
typedef struct {
    u32 cmd;
    u32 n;
    s32 out[16];
    u32 last;
} TexCmd;
void func_02035c68(u32 *m) {   // load the texture matrix, forcing identity parts for unset components
    TexCmd c;
    if (m[0] & 8) {
        c.cmd = 0x101610;
    } else {
        c.cmd = 0x101810;
    }
    c.n = 3;
    c.last = 2;
    c.out[15] = 0x1000;
    c.out[14] = 0;
    c.out[11] = 0;
    c.out[10] = 0;
    c.out[9] = 0;
    c.out[8] = 0;
    c.out[7] = 0;
    c.out[6] = 0;
    c.out[3] = 0;
    c.out[2] = 0;
    if (m[0] & 1) {
        m[7] = 0x1000;
        m[6] = 0x1000;
    }
    if (m[0] & 2) {
        *(s16 *) ((u8 *) m + 0x22) = 0x1000;
        *(s16 *) ((u8 *) m + 0x20) = 0;
    }
    if (m[0] & 4) {
        m[10] = 0;
        m[9] = 0;
    }
    data_020a5860[m[0] & 7](c.out, (u8 *) m);
    if (m[12] != 0x1000) {
        c.out[0] = FxMul(m[12], c.out[0]);
        c.out[1] = FxMul(m[12], c.out[1]);
        c.out[12] = FxMul(m[12], c.out[12]);
    }
    if (m[13] != 0x1000) {
        c.out[4] = FxMul(m[13], c.out[4]);
        c.out[5] = FxMul(m[13], c.out[5]);
        c.out[13] = FxMul(m[13], c.out[13]);
    }
    SendFifoCommand(c.cmd, (u32 *) &c + 1, 0x12);
}
u32 func_02035df0(void) {
    return 0;
}    // default texture VRAM allocator (fails)
s32 func_02035df8(void) {
    return -1;
}   // default texture VRAM free
u32 func_02035e00(u32 v1, int v2, u32 v3) {
    return 0;
}    // default palette VRAM allocator (fails)
int func_02035e08(u32 v1) {
    return -1;
}   // default palette VRAM free

typedef struct {
    u32 start;
    u32 end;
    u32 enabled;
    u32 mapped;
    u32 pad10;
    u32 pad14;
} TexSlot;   // 0x18 bytes
extern TexSlot data_020a58ac[5];
extern TexSlot *data_020a5890[]; // slot pointers: two for 4x4 texels, then five (written from +8 by SetTexSlotOrder)
// The same five pointers under the second label the gap data already carries. AllocTexSlotKey's normal loop takes its
// base from a pool word for 0x020a5898 kept as a separate constant (ldr [base, i, lsl #2] with the base in lr); a
// pointer local into data_020a5890 is coloured after the temporaries (r6), and indexing it directly folds the +8 into
// the load. Stand-in for a layout still to be worked out, like data_020d53e4_h.
extern TexSlot *data_020a5898[5];
extern u16 data_022115d8;
void SetTexSlotOrder(u32 a, u32 b, u32 c, u32 d, u32 e) { // order the five texture slots
    data_020a5890[2] = &data_020a58ac[a];
    data_020a5890[3] = &data_020a58ac[b];
    data_020a5890[4] = &data_020a58ac[c];
    data_020a5890[5] = &data_020a58ac[d];
    data_020a5890[6] = &data_020a58ac[e];
}
extern u32 AllocTexSlotKey(u32 size, int is4x4, u32 opt);
extern int func_020360c4(u32 key);
typedef u32 (*GfdAllocFn)(u32 size, int is4x4, u32 opt);
typedef int (*GfdFreeFn)(u32 key);
extern GfdAllocFn data_020a5880;
extern GfdFreeFn data_020a5884;
extern void ResetTexSlots(void);
void SetupTexSlots(u16 mode, BOOL install) {
    if (mode <= 2) {
        SetTexSlotOrder(4, 3, 2, 0, 1);
    } else {
        SetTexSlotOrder(4, 3, 0, 2, 1);
    }
    data_022115d8 = mode;
    ResetTexSlots();
    if (install) {
        data_020a5880 = AllocTexSlotKey;
        data_020a5884 = func_020360c4;
    }
}
void ResetTexSlots(void) {
    int i;
    TexSlot *s = data_020a58ac;
    u32 n = data_022115d8;
    if (n > 1) {
        n++;
    }
    for (i = 0; i < 5; i++, s++) {
        if (i < (int) n) {
            s->enabled = 1;
        } else {
            s->enabled = 0;
        }
        if (s->mapped != 0) {
            s->start = 0;
            s->end = 0x10000;
        } else {
            s->start = 0;
            s->end = 0x20000;
        }
    }
}
// Read through a const pointer, the size check keeps its own loads: start/end are loaded again for the update.
static inline u32 FreeSize(const TexSlot *s) {
    return s->end - s->start;
}
static inline int Alloc4x4(u32 *key, u32 aligned) {
    int i;
    for (i = 0; i < 2; i++) {
        TexSlot *s = data_020a5890[i];
        TexSlot *idx;
        if (s->enabled == 0) {
            continue;
        }
        if (FreeSize(s) < aligned) {
            continue;
        }
        switch (*(u16 *) ((u8 *) s + 0x10)) {
            case 0:
                idx = &data_020a58ac[1];
                break;
            case 3:
                idx = &data_020a58ac[2];
                break;
            default:
                idx = 0;
                break;
        }
        if (idx->enabled == 0) {
            continue;
        }
        if (FreeSize(idx) < (aligned >> 1)) {
            continue;
        }
        {
            u32 start = s->start;
            s->start = start + aligned;
            idx->start += aligned >> 1;
            *key = start + s->pad14;
        }
        return 1;
    }
    return 0;
}
static inline int AllocNormal(u32 *key, u32 aligned) {
    int i;
    for (i = 0; i < 5; i++) {
        TexSlot *s = data_020a5898[i];
        if (s->enabled == 0) {
            continue;
        }
        if (FreeSize(s) < aligned) {
            continue;
        }
        s->end = s->end - aligned;
        *key = s->end + s->pad14;
        return 1;
    }
    return 0;
}
u32 AllocTexSlotKey(u32 size, int is4x4, u32 opt) {
    u32 key;
    u32 aligned;
    int ok;
    if (size == 0) {
        aligned = 0x10;
    } else {
        aligned = (size + 0xf) & ~0xf;
    }
    if (aligned >= 0x7fff0) {
        return 0;
    }
    if (is4x4) {
        ok = Alloc4x4(&key, aligned);
    } else {
        ok = AllocNormal(&key, aligned);
    }
    if (ok == 0) {
        return 0;
    }
    return ((aligned >> 4) << 16) | ((key << 13) >> 16) | (is4x4 << 31);
}

extern void func_02035788(s32 *out, u8 *p);
extern void func_020358dc(s32 *out, u8 *p);
extern void func_020359bc(s32 *out, u8 *p);
extern void func_02035a40(s32 *out, u8 *p);
extern void func_02035a94(s32 *out, u8 *p);
extern void func_02035b60(s32 *out, u8 *p);
extern void func_02035c04(s32 *out, u8 *p);
extern void func_02035c44(s32 *out, u8 *p);
MtxSampleFn5860 data_020a5860[8] = {
    func_02035788, func_020358dc, func_020359bc, func_02035a40,
    func_02035a94, func_02035b60, func_02035c04, func_02035c44,
};
TexSlot *data_020a5890[2] = {&data_020a58ac[0], &data_020a58ac[3]};
TexSlot *data_020a5898[5] = {&data_020a58ac[4], &data_020a58ac[3], &data_020a58ac[0], &data_020a58ac[2],
                             &data_020a58ac[1]};
TexSlot data_020a58ac[5] = {
    {0xffffffff, 0xffffffff, 0, 0, 0xffff0000, 0x00000000}, {0xffffffff, 0xffffffff, 0, 1, 0xffff0001, 0x00020000},
    {0xffffffff, 0xffffffff, 0, 1, 0xffff0002, 0x00030000}, {0xffffffff, 0xffffffff, 0, 0, 0xffff0003, 0x00040000},
    {0xffffffff, 0xffffffff, 0, 0, 0xffff0004, 0x00060000},
};

GfdAllocFn data_020a5888 = func_02035e00;
GfdFreeFn data_020a588c = func_02035e08;
