/* CRI middleware init/exit */
#include "cri_state.h"
#include "cri_stm_c.h"
#include "cri_init.h"
#include "cri_err.h"
#include "cri_stm.h"
#include "cri_adx_finish.h"
#include "cri_misc_tail.h"
#include "cri_adx_ctrl.h"
#include "cri_adx.h"
#include "cri_adx_buf.h"
#include "cri_adx_err.h"
#include "cri_adx_obj.h"
#include "cri_adx_player.h"
#include "cri_adx_vol.h"
#include "cri_fs.h"
#include "cri_ring.h"
#include "cri_ring2.h"

extern Adx gCriDrv[4];
extern CriHook gCriHook;
extern CriStmSys gCriStmSys;
extern CriStm gCriStm[4];

const char gAdxVersion[] = "\nADXT/NITRO Ver.10.56 Build:Apr 28 2008 14:12:39\n\0Append: MW4020\n";
#pragma explicit_zero_data on
char *gAdxVersionPtr = 0;
#pragma explicit_zero_data reset

extern void CriStmAddRef(void);
extern int AdxExecTsvr(void);
extern int AdxExecFssvr(void);
extern void CriStmReleaseRef(void);
extern void AdxExecMainThrdInner(void);

int gCriSys = 0;
int gAdxInitData[5] = {0};

int AdxExecTsvr(void) {
    AdxAdvanceAll();
    return 0;
}

int AdxExecFssvr(void) {
    CriExecFsServer();
    return 0;
}

/* Counted: the set-up runs on the first call only; the two lines before the refcnt test run on every call. */
void CriInit(void) {
    gAdxVersionPtr = (char *) gAdxVersion;
    CriSetCrwVersionPtr();
    if (gAdxInitData[3] == 0) {
        CriAdxLockAddRef();
        CriAdxLockEnter();
        CriPool3AddRef();
        CriRingPoolAddRef();
        CriBufPoolAddRef();
        CriErrInit();
        StmPoolAddRef();
        CriStmAddRef();
        CriNopInitHookBeforeRna();
        RnaAddRef();
        CriNopInitHookAfterRna();
        CriSvmAddRef();
        RnaSetMsgCallback(CriForwardRnaErr, 0);
        CriNopSetMsgCallback(CriForwardErr, 0);
        __clear(gCriDrv, sizeof(gCriDrv));
        CriFuncTableSet(2, 1, (void *) AdxExecTsvr, 0, "adxt_exec_tsvr");
        gAdxInitData[4] = CriFuncTableAdd(4, (void *) AdxExecFssvr, 0, "adxt_exec_fssvr");
        gAdxInitData[1] = CriFuncTableAdd(5, (void *) AdxExecMainThrdCallback, 0, "adxt_exec_main_thrd");
        gAdxInitData[0] = 0;
        gCriSys = 0;
        AdxSetExecRate(0x3c);
        CriAdxLockLeave();
    }
    gAdxInitData[3]++;
}

/* Counted: the clean-up runs when the last reference goes. */
void CriExit(void) {
    int i;
    Adx *adx;
    if (gAdxInitData[3] <= 0) {
        CriSendText("E2006100201: ADXT_Finish function has been executed before initialization.");
        return;
    }
    if (--gAdxInitData[3] != 0) {
        return;
    }
    AdxDeallocAll();
    RnaReleaseRef();
    CriNopFinishHookBeforePool();
    StmPoolReleaseRef();
    CriNopFinishHookAfterPool();
    CriAdxLockEnter();
    CriFuncTableRemove(2, 1);
    CriFuncTableRemove(4, gAdxInitData[4]);
    CriFuncTableRemove(5, gAdxInitData[1]);
    CriSvmReleaseRef();
    CriStmReleaseRef();
    CriErrExit();
    CriBufPoolReleaseRef();
    CriRingPoolReleaseRef();
    CriPool3ReleaseRef();
    CriAdxLockLeave();
    CriAdxLockReleaseRef();
    adx = gCriDrv;
    for (i = 0; i < 4; i++) {
        if (adx->used != 0) {
            CriSendText("E2005041230: ADXT handle is still active.");
            AdxDealloc(adx);
        }
        adx++;
    }
}

void AdxExecMainThrd(void) {
    CriAdxApiEnter();
    AdxExecMainThrdInner();
    CriAdxApiLeave();
}

void AdxExecMainThrdInner(void) {
    if (gCriHook.pre) {
        gCriHook.pre(gCriHook.preArg);
    }
    CriNopExecMainThrd();
    if (gCriHook.post) {
        gCriHook.post(gCriHook.postArg);
    }
}

void CriStmAddRef(void) {
    if (gCriStmSys.refcnt == 0) {
        CriObjInitAll();
        __clear(gCriStm, sizeof(gCriStm));
    }
    gCriStmSys.refcnt++;
}

void CriStmReleaseRef(void) {
    volatile CriStmSys *sys = &gCriStmSys;
    sys->refcnt--;
    if (sys->refcnt != 0) {
        return;
    }
    __clear(gCriStm, sizeof(gCriStm));
}

Adx gCriDrv[4];
