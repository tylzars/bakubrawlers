// Functions of each modelling tool: joint scale, joint SRT and texture matrix.
#include <nnsys/private/nns_g3d.h>

typedef void (*SbcTransFn)(u32 *m, s32 *v, u8 *idx, u32 flags);
typedef void (*SbcSendFn)(u32 *m);

extern void NNSi_G3dSendJointSRTBasic(u32 *m);
extern void NNSi_G3dSendJointSRTMaya(u32 *m);
extern void NNSi_G3dSendJointSRTSi3d(u32 *m);
extern void NNSi_G3dGetJointScaleBasic(u32 *m, s32 *v, u8 *idx, u32 flags);
extern void NNSi_G3dGetJointScaleMaya(u32 *m, s32 *v, u8 *idx, u32 flags);
extern void NNSi_G3dGetJointScaleSi3d(u32 *m, s32 *v, u8 *idx, u32 flags);
extern void NNSi_G3dSendTexSRTMaya(u32 *m);
extern void NNSi_G3dSendTexSRTSi3d(u32 *mm);
extern void NNSi_G3dSendTexSRT3dsMax(u32 *mm);
extern void NNSi_G3dSendTexSRTXsi(u32 *m);

SbcTransFn NNS_G3dGetJointScale_FuncArray[3] = {
    NNSi_G3dGetJointScaleBasic,
    NNSi_G3dGetJointScaleMaya,
    NNSi_G3dGetJointScaleSi3d,
};
SbcSendFn NNS_G3dSendJointSRT_FuncArray[3] = {
    NNSi_G3dSendJointSRTBasic,
    NNSi_G3dSendJointSRTMaya,
    NNSi_G3dSendJointSRTSi3d,
};
SbcSendFn NNS_G3dSendTexSRT_FuncArray[4] = {
    NNSi_G3dSendTexSRTMaya,
    NNSi_G3dSendTexSRTSi3d,
    NNSi_G3dSendTexSRT3dsMax,
    NNSi_G3dSendTexSRTXsi,
};
