// NitroSystem Gfd: the default VRAM key functions and the pointers to the ones in use.
#include <nnsys/private/nns_g3d.h>

typedef u32 (*GfdAllocFn)(u32 size, int isTex4x4, u32 opt);
typedef int (*GfdFreeFn)(u32 key);

u32 NopAlwaysZeroAllocTexVramKey(u32 size, int isTex4x4, u32 opt) {
    return 0;
}    // default texture VRAM allocator (fails)
s32 NopAlwaysMinusOneFreeTexVramKey(u32 key) {
    return -1;
}   // default texture VRAM free
u32 NopAlwaysZeroAllocPlttVramKey(u32 size, int isTex4x4, u32 opt) {
    return 0;
}    // default palette VRAM allocator (fails)
int NopAlwaysMinusOneFreePlttVramKey(u32 key) {
    return -1;
}   // default palette VRAM free

GfdAllocFn NNS_GfdDefaultFuncAllocPlttVram = NopAlwaysZeroAllocPlttVramKey;
GfdFreeFn NNS_GfdDefaultFuncFreeTexVram = NopAlwaysMinusOneFreeTexVramKey;
GfdAllocFn NNS_GfdDefaultFuncAllocTexVram = NopAlwaysZeroAllocTexVramKey;
GfdFreeFn NNS_GfdDefaultFuncFreePlttVram = NopAlwaysMinusOneFreePlttVramKey;
