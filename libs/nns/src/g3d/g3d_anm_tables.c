// Default animation functions, and the init function of each animation format.
#include <nnsys/private/nns_g3d.h>

typedef void (*AnmInitCall)(AnmObj *, u8 *, u8 *);
typedef BOOL (*BlendVisFn)(u32 *out, AnmObj *o, u32 idx);
typedef BOOL (*BlendJntFn)(u8 *out, AnmObj *list, u32 idx);
typedef BOOL (*BlendMatFn)(void *out, AnmObj *o, u32 idx);
typedef void (*AnmVisFn)(u32 *out, u8 *obj, u32 idx);
typedef void (*AnmJointFn)(void *out, AnmObj *obj, int idx);
typedef void (*AnmMatFn)(u32 *out, u8 *obj, u32 idx);
typedef void (*AnmNodeFn)(u8 *out, u8 *obj, u32 idx);
typedef struct {
    u8 category;
    u8 pad;
    u16 revision;
    AnmInitCall init;
} AnmInit;

extern void NNSi_G3dAnmObjInitNsBma(AnmObj *o, u8 *anm, u8 *mdl);
extern void NNSi_G3dAnmObjInitNsBtp(AnmObj *o, u8 *anm, u8 *mdl);
extern void NNSi_G3dAnmObjInitNsBta(AnmObj *o, u8 *anm, u8 *mdl);
extern void NNSi_G3dAnmObjInitNsBva(AnmObj *o, u8 *anm, u8 *mdl);
extern void NNSi_G3dAnmObjInitNsBca(AnmObj *obj, u8 *res, u8 *mdl);
extern void NNSi_G3dAnmCalcNsBva(u32 *out, u8 *obj, u32 idx);
extern void NNSi_G3dAnmCalcNsBca(void *out, AnmObj *obj, int idx);
extern void NNSi_G3dAnmCalcNsBta(u8 *out, u8 *obj, u32 idx);
extern void NNSi_G3dAnmCalcNsBtp(u8 *out, u8 *obj, u32 idx);
extern void NNSi_G3dAnmCalcNsBma(u32 *out, u8 *obj, u32 idx);
extern BOOL NNSi_G3dAnmBlendVis(u32 *out, AnmObj *o, u32 idx);
extern BOOL NNSi_G3dAnmBlendJnt(u8 *out, AnmObj *list, u32 idx);
extern BOOL NNSi_G3dAnmBlendMat(void *out, AnmObj *o, u32 idx);

BlendMatFn NNS_G3dFuncBlendMatDefault = NNSi_G3dAnmBlendMat;

AnmInit NNS_G3dAnmObjInitFuncArray[10] = {
    {'M', 0, 0x4d41, NNSi_G3dAnmObjInitNsBma},
    {'M', 0, 0x5450, NNSi_G3dAnmObjInitNsBtp},
    {'M', 0, 0x5441, NNSi_G3dAnmObjInitNsBta},
    {'V', 0, 0x5641, NNSi_G3dAnmObjInitNsBva},
    {'J', 0, 0x4341, NNSi_G3dAnmObjInitNsBca},
    {0, 0, 0x0000, 0},
    {0, 0, 0x0000, 0},
    {0, 0, 0x0000, 0},
    {0, 0, 0x0000, 0},
    {0, 0, 0x0000, 0},
};

BlendVisFn NNS_G3dFuncBlendVisDefault = NNSi_G3dAnmBlendVis;
AnmMatFn NNS_G3dFuncAnmMatNsBmaDefault = NNSi_G3dAnmCalcNsBma;
AnmNodeFn NNS_G3dFuncAnmMatNsBtpDefault = NNSi_G3dAnmCalcNsBtp;
AnmNodeFn NNS_G3dFuncAnmMatNsBtaDefault = NNSi_G3dAnmCalcNsBta;
BlendJntFn NNS_G3dFuncBlendJntDefault = NNSi_G3dAnmBlendJnt;

AnmVisFn NNS_G3dFuncAnmVisNsBvaDefault = NNSi_G3dAnmCalcNsBva;
AnmJointFn NNS_G3dFuncAnmJntNsBcaDefault = NNSi_G3dAnmCalcNsBca;
u32 NNS_G3dAnmFmtNum = 5;
