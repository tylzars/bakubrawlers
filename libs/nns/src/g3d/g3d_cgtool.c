// Functions of each modelling tool: joint scale, joint SRT and texture matrix.
#include <nnsys/private/nns_g3d.h>

typedef void (*SbcTransFn)(u32 *m, s32 *v, u8 *idx, u32 flags);
typedef void (*SbcSendFn)(u32 *m);

extern void func_0203437c(u32 *m);
extern void func_02034438(u32 *m);
extern void func_02034c30(u32 *m);
extern void func_020343f8(u32 *m, s32 *v, u8 *idx, u32 flags);
extern void func_020344fc(u32 *m, s32 *v, u8 *idx, u32 flags);
extern void func_02034d5c(u32 *m, s32 *v, u8 *idx, u32 flags);
extern void func_02034ae8(u32 *m);
extern void func_02034f78(u32 *mm);
extern void func_02035640(u32 *mm);
extern void func_02035c68(u32 *m);

SbcTransFn data_020a5804[3] = {
    func_020343f8,
    func_020344fc,
    func_02034d5c,
};
SbcSendFn data_020a57f8[3] = {
    func_0203437c,
    func_02034438,
    func_02034c30,
};
SbcSendFn data_020a5810[4] = {
    func_02034ae8,
    func_02034f78,
    func_02035640,
    func_02035c68,
};
