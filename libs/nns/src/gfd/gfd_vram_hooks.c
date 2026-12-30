// NitroSystem Gfd: the default VRAM key functions and the pointers to the ones in use.
#include <nnsys/private/nns_g3d.h>

typedef u32 (*GfdAllocFn)(u32 size, int isTex4x4, u32 opt);
typedef int (*GfdFreeFn)(u32 key);

u32 func_02035df0(u32 size, int isTex4x4, u32 opt) {
    return 0;
}    // default texture VRAM allocator (fails)
s32 func_02035df8(u32 key) {
    return -1;
}   // default texture VRAM free
u32 func_02035e00(u32 size, int isTex4x4, u32 opt) {
    return 0;
}    // default palette VRAM allocator (fails)
int func_02035e08(u32 key) {
    return -1;
}   // default palette VRAM free

GfdAllocFn NNS_GfdDefaultFuncAllocPlttVram = func_02035e00;
GfdFreeFn data_020a5884 = func_02035df8;
GfdAllocFn data_020a5880 = func_02035df0;
GfdFreeFn NNS_GfdDefaultFuncFreePlttVram = func_02035e08;
