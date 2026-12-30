#include "cri_adx_api.h"
#include "cri_adx_vobj.h"
#include "cri_adx_pool.h"
#include "cri_err.h"
#include "cri_thread.h"
extern int data_020afa58;
extern Pool *data_020afa5c;
extern char data_020afa60[];
const char *const data_0209e4a8 = data_020afa60;

int CriFuncTableRunAll(void);
int func_0204e934(int x);
PoolObj *GlobalPoolAllocObjInner(PoolCfg *a, char *b, int c);
void GlobalPoolDeallocObjInner(PoolObj *a);
int GlobalPoolComputeWorkSizeInner(PoolCfg *a);
void func_0204ea90(PoolObj *a, const char *b);
void func_0204eab8(PoolObj *a);
void func_0204eae8(PoolObj *a, int b);
int func_0204eb18(PoolObj *a);
void func_0204eb48(PoolObj *a, int b);
void func_0204eb78(PoolObj *a, int b);
void func_0204eba8(PoolObj *a, int b);
void func_0204ebd8(PoolObj *a, int b);
void func_0204ec08(PoolObj *a, int b);
void func_0204ec38(PoolObj *a, int b);
void func_0204ec60(PoolObj *a);
void func_0204ec88(PoolObj *a);
void *func_0204ecc0(PoolObj *a, int b);

int data_020afa58 = -1;

void func_0204e844(int v) {
    data_020afa58 = v;
}

int func_0204e854(void) {
    switch (func_0204e934(data_020afa58)) {
        case -1:
            break;
        case 1:
            CriFuncTableRunAll();
            break;
        case 2:
            CriFuncTableRun5();
            break;
        case 3:
            CriFuncTableRun6();
            CriFuncTableRun7();
            break;
    }
    return 0;
}

int func_0204e8ac(void) {
    switch (func_0204e934(data_020afa58)) {
        case -1:
        case 0:
        case 1:
            break;
        case 2:
            CriFuncTableRun0();
            break;
        case 3:
            CriFuncTableRun0();
            CriFuncTableRun1();
            CriFuncTableRun2();
            CriFuncTableRun3();
            CriFuncTableRun5();
            break;
    }
    return 0;
}

int CriFuncTableRunAll(void) {
    CriFuncTableRun0();
    CriFuncTableRun1();
    CriFuncTableRun2();
    CriFuncTableRun3();
    CriFuncTableRun4();
    CriFuncTableRun5();
    CriFuncTableRun6();
    CriFuncTableRun7();
    return 0;
}

int func_0204e934(int x) {
    if (x != -1) {
        return x;
    }
    if (func_02047680() == 1) {
        return 2;
    }
    return 1;
}

int GlobalPoolAddRef(void) {
    return PoolAddRef(data_020afa5c, data_0209e4a8);
}   /* PoolAddRef reads no 2nd argument */
void GlobalPoolReleaseRef(void) {
    PoolReleaseRef(data_020afa5c);
}   /* PoolReleaseRef is void: no result */
PoolObj *GlobalPoolAllocObj(PoolCfg *a, char *b, int c) {
    PoolObj *r;
    func_0204ed44();
    r = GlobalPoolAllocObjInner(a, b, c);
    func_0204ed48();
    return r;
}
PoolObj *GlobalPoolAllocObjInner(PoolCfg *a, char *b, int c) {
    return PoolAllocObj(data_020afa5c, a, b, c);
}
void GlobalPoolDeallocObj(PoolObj *a) {
    func_0204ed44();
    GlobalPoolDeallocObjInner(a);
    func_0204ed48();
}
void GlobalPoolDeallocObjInner(PoolObj *a) {
    PoolDeallocObj(data_020afa5c, a);
}
int GlobalPoolComputeWorkSize(PoolCfg *a) {
    int r;
    func_0204ed44();
    r = GlobalPoolComputeWorkSizeInner(a);
    func_0204ed48();
    return r;
}
int GlobalPoolComputeWorkSizeInner(PoolCfg *a) {
    return PoolComputeWorkSize(data_020afa5c, a);
}
void func_0204ea6c(PoolObj *a, const char *b) {
    func_0204ed44();
    func_0204ea90(a, b);
    func_0204ed48();
}
void func_0204ea90(PoolObj *a, const char *b) {
    PoolObjStart(a, b);
}
void func_0204ea9c(PoolObj *a) {
    func_0204ed44();
    func_0204eab8(a);
    func_0204ed48();
}
void func_0204eab8(PoolObj *a) {
    PoolObjStop(a);
}
void func_0204eac4(PoolObj *a, int b) {
    func_0204ed44();
    func_0204eae8(a, b);
    func_0204ed48();
}
void func_0204eae8(PoolObj *a, int b) {
    func_0204f878(a, b);
}
int func_0204eaf4(PoolObj *a) {
    int r;
    func_0204ed44();
    r = func_0204eb18(a);
    func_0204ed48();
    return r;
}
int func_0204eb18(PoolObj *a) {
    return PoolObjGetState(a);
}
void func_0204eb24(PoolObj *a, int b) {
    func_0204ed44();
    func_0204eb48(a, b);
    func_0204ed48();
}
void func_0204eb48(PoolObj *a, int b) {
    PoolObjSetVolume(a, b);
}
void func_0204eb54(PoolObj *a, int b) {
    func_0204ed44();
    func_0204eb78(a, b);
    func_0204ed48();
}
void func_0204eb78(PoolObj *a, int b) {
    func_0204fa04(a, b);
}
void func_0204eb84(PoolObj *a, int b) {
    func_0204ed44();
    func_0204eba8(a, b);
    func_0204ed48();
}
void func_0204eba8(PoolObj *a, int b) {
    func_0204fa0c(a, b);
}
void func_0204ebb4(PoolObj *a, int b) {
    func_0204ed44();
    func_0204ebd8(a, b);
    func_0204ed48();
}
void func_0204ebd8(PoolObj *a, int b) {
    func_0204fa14(a, b);
}
void func_0204ebe4(PoolObj *a, int b) {
    func_0204ed44();
    func_0204ec08(a, b);
    func_0204ed48();
}
void func_0204ec08(PoolObj *a, int b) {
    func_0204fa1c(a, b);
}
void func_0204ec14(PoolObj *a, int b) {
    func_0204ed44();
    func_0204ec38(a, b);
    func_0204ed48();
}
void func_0204ec38(PoolObj *a, int b) {
    func_0204fa24(a, b);
}
void func_0204ec44(PoolObj *a) {
    func_0204ed44();
    func_0204ec60(a);
    func_0204ed48();
}
void func_0204ec60(PoolObj *a) {
    func_0204fa2c(a);
}
void func_0204ec6c(PoolObj *a) {
    func_0204ed44();
    func_0204ec88(a);
    func_0204ed48();
}
void func_0204ec88(PoolObj *a) {
    func_0204fad4(a);
}
void *func_0204ec94(PoolObj *a, int b) {
    void *r;
    func_0204ed44();
    r = func_0204ecc0(a, b);
    func_0204ed48();
    return r;
}
void *func_0204ecc0(PoolObj *a, int b) {
    return PoolObjGetAdx(a, b);
}
int func_0204eccc(PoolObj *a) {
    int r;
    func_0204ed44();
    r = func_0204ecf0(a);
    func_0204ed48();
    return r;
}
