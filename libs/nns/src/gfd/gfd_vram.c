// NitroSystem Gfd: frame texture VRAM manager.
#include <nnsys/private/nns_g3d.h>
u16 frmExVramMan_;

typedef struct {
    u32 start;
    u32 end;
    u32 enabled;
    u32 mapped;
    u32 pad10;
    u32 pad14;
} TexSlot;   // 0x18 bytes
extern TexSlot vramRegions_[5];
extern TexSlot
    *tex4x4SearchArray_[]; // slot pointers: two for 4x4 texels, then five (written from +8 by SetTexSlotOrder)
// the five slot pointers AllocTexSlotKey searches
extern TexSlot *texNrmSearchArray_[5];
extern u16 frmExVramMan_;
void SetTexSlotOrder(u32 slot0, u32 slot1, u32 slot2, u32 slot3, u32 slot4) { // order the five texture slots
    tex4x4SearchArray_[2] = &vramRegions_[slot0];
    tex4x4SearchArray_[3] = &vramRegions_[slot1];
    tex4x4SearchArray_[4] = &vramRegions_[slot2];
    tex4x4SearchArray_[5] = &vramRegions_[slot3];
    tex4x4SearchArray_[6] = &vramRegions_[slot4];
}
extern u32 AllocTexSlotKey(u32 size, int is4x4, u32 opt);
extern int NNS_GfdFreeFrmTexVram(u32 key);
typedef u32 (*GfdAllocFn)(u32 size, int is4x4, u32 opt);
typedef int (*GfdFreeFn)(u32 key);
extern GfdAllocFn NNS_GfdDefaultFuncAllocTexVram;
extern GfdFreeFn NNS_GfdDefaultFuncFreeTexVram;
extern void ResetTexSlots(void);
void SetupTexSlots(u16 mode, BOOL install) {
    if (mode <= 2) {
        SetTexSlotOrder(4, 3, 2, 0, 1);
    } else {
        SetTexSlotOrder(4, 3, 0, 2, 1);
    }
    frmExVramMan_ = mode;
    ResetTexSlots();
    if (install) {
        NNS_GfdDefaultFuncAllocTexVram = AllocTexSlotKey;
        NNS_GfdDefaultFuncFreeTexVram = NNS_GfdFreeFrmTexVram;
    }
}
void ResetTexSlots(void) {
    int i;
    TexSlot *s = vramRegions_;
    u32 n = frmExVramMan_;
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
static inline u32 FreeSize(const TexSlot *texSlot) {
    return texSlot->end - texSlot->start;
}
static inline int Alloc4x4(u32 *key, u32 aligned) {
    int i;
    for (i = 0; i < 2; i++) {
        TexSlot *s = tex4x4SearchArray_[i];
        TexSlot *idx;
        if (s->enabled == 0) {
            continue;
        }
        if (FreeSize(s) < aligned) {
            continue;
        }
        switch (*(u16 *) ((u8 *) s + 0x10)) {
            case 0:
                idx = &vramRegions_[1];
                break;
            case 3:
                idx = &vramRegions_[2];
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
        TexSlot *s = texNrmSearchArray_[i];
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

TexSlot *tex4x4SearchArray_[2] = {&vramRegions_[0], &vramRegions_[3]};
TexSlot *texNrmSearchArray_[5] = {&vramRegions_[4], &vramRegions_[3], &vramRegions_[0], &vramRegions_[2],
                                  &vramRegions_[1]};
TexSlot vramRegions_[5] = {
    {0xffffffff, 0xffffffff, 0, 0, 0xffff0000, 0x00000000}, {0xffffffff, 0xffffffff, 0, 1, 0xffff0001, 0x00020000},
    {0xffffffff, 0xffffffff, 0, 1, 0xffff0002, 0x00030000}, {0xffffffff, 0xffffffff, 0, 0, 0xffff0003, 0x00040000},
    {0xffffffff, 0xffffffff, 0, 0, 0xffff0004, 0x00060000},
};
