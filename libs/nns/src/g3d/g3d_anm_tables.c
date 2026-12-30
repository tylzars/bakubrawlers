// Default animation functions, and the init function of each animation format.
#include <nnsys/private/nns_g3d.h>

typedef void (*AnmInitCall)(AnmObj *, u8 *, u8 *);
typedef BOOL (*BlendMatFn)(u32 *out, AnmObj *o, u32 idx);
typedef BOOL (*BlendJntFn)(u8 *out, AnmObj *list, u32 idx);
typedef BOOL (*BlendVisFn)(void *out, AnmObj *o, u32 idx);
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

extern void func_02033a80(AnmObj *o, u8 *anm, u8 *mdl);
extern void func_02034068(AnmObj *o, u8 *anm, u8 *mdl);
extern void func_02033f50(AnmObj *o, u8 *anm, u8 *mdl);
extern void NNSi_G3dAnmObjInitNsBva(AnmObj *o, u8 *anm, u8 *mdl);
extern void func_01ff9804(AnmObj *obj, u8 *res, u8 *mdl);
extern void func_02034344(u32 *out, u8 *obj, u32 idx);
extern void func_01ff9880(void *out, AnmObj *obj, int idx);
extern void func_02034024(u8 *out, u8 *obj, u32 idx);
extern void func_02034284(u8 *out, u8 *obj, u32 idx);
extern void func_02033b54(u32 *out, u8 *obj, u32 idx);
extern BOOL func_02032c40(u32 *out, AnmObj *o, u32 idx);
extern BOOL func_02032854(u8 *out, AnmObj *list, u32 idx);
extern BOOL func_02032778(void *out, AnmObj *o, u32 idx);

BlendVisFn data_020a57a4 = func_02032778;

AnmInit data_020a57a8[10] = {
    {'M', 0, 0x4d41, func_02033a80},
    {'M', 0, 0x5450, func_02034068},
    {'M', 0, 0x5441, func_02033f50},
    {'V', 0, 0x5641, NNSi_G3dAnmObjInitNsBva},
    {'J', 0, 0x4341, func_01ff9804},
    {0, 0, 0x0000, 0},
    {0, 0, 0x0000, 0},
    {0, 0, 0x0000, 0},
    {0, 0, 0x0000, 0},
    {0, 0, 0x0000, 0},
};

BlendMatFn data_020a579c = func_02032c40;
AnmMatFn data_020a5798 = func_02033b54;
AnmNodeFn data_020a5794 = func_02034284;
AnmNodeFn data_020a5790 = func_02034024;
BlendJntFn data_020a57a0 = func_02032854;

AnmVisFn NNS_G3dFuncAnmVisNsBvaDefault = func_02034344;
AnmJointFn data_020a578c = func_01ff9880;
u32 data_020a5784 = 5;
