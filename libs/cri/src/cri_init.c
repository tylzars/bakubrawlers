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

const char data_0209e324[] = "\nADXT/NITRO Ver.10.56 Build:Apr 28 2008 14:12:39\n\0Append: MW4020\n";
#pragma explicit_zero_data on
char *data_020aca44 = 0;
#pragma explicit_zero_data reset

extern void func_02040704(void);
extern int func_0204046c(void);
extern int func_0204047c(void);
extern void func_02040764(void);
extern void func_020406c4(void);

int gCriSys = 0;
int data_02215dc0[5] = {0};

int func_0204046c(void) {
    func_0204327c();
    return 0;
}

int func_0204047c(void) {
    func_0204035c();
    return 0;
}

/* Counted: the set-up runs on the first call only; the two lines before the refcnt test run on every call. */
void CriInit(void) {
    data_020aca44 = (char *) data_0209e324;
    func_02051540();
    if (data_02215dc0[3] == 0) {
        func_0203ed54();
        func_0203eda4();
        func_02045f78();
        CriRingPoolAddRef();
        CriBufPoolAddRef();
        func_02040110();
        StmPoolAddRef();
        func_02040704();
        func_02051508();
        func_020478cc();
        func_0205151c();
        func_0204668c();
        func_020478e4(func_0204043c, 0);
        func_0205152c(func_0204044c, 0);
        __clear(gCriDrv, sizeof(gCriDrv));
        CriFuncTableSet(2, 1, (void *) func_0204046c, 0, "adxt_exec_tsvr");
        data_02215dc0[4] = CriFuncTableAdd(4, (void *) func_0204047c, 0, "adxt_exec_fssvr");
        data_02215dc0[1] = CriFuncTableAdd(5, (void *) func_0204045c, 0, "adxt_exec_main_thrd");
        data_02215dc0[0] = 0;
        gCriSys = 0;
        func_0204324c(0x3c);
        func_0203edb0();
    }
    data_02215dc0[3]++;
}

/* Counted: the clean-up runs when the last reference goes. */
void CriExit(void) {
    int i;
    Adx *p;
    if (data_02215dc0[3] <= 0) {
        CriSendText("E2006100201: ADXT_Finish function has been executed before initialization.");
        return;
    }
    if (--data_02215dc0[3] != 0) {
        return;
    }
    AdxDeallocAll();
    func_020478d8();
    func_0205150c();
    StmPoolReleaseRef();
    func_02051520();
    func_0203eda4();
    CriFuncTableRemove(2, 1);
    CriFuncTableRemove(4, data_02215dc0[4]);
    CriFuncTableRemove(5, data_02215dc0[1]);
    func_020466bc();
    func_02040764();
    func_02040140();
    CriBufPoolReleaseRef();
    CriRingPoolReleaseRef();
    func_02045fe8();
    func_0203edb0();
    func_0203ed7c();
    p = gCriDrv;
    for (i = 0; i < 4; i++) {
        if (p->used != 0) {
            CriSendText("E2005041230: ADXT handle is still active.");
            AdxDealloc(p);
        }
        p++;
    }
}

void func_020406b0(void) {
    func_0203edbc();
    func_020406c4();
    func_0203edc0();
}

void func_020406c4(void) {
    if (gCriHook.pre) {
        gCriHook.pre(gCriHook.preArg);
    }
    func_0205153c();
    if (gCriHook.post) {
        gCriHook.post(gCriHook.postArg);
    }
}

void func_02040704(void) {
    if (gCriStmSys.refcnt == 0) {
        func_0203e07c();
        __clear(gCriStm, sizeof(gCriStm));
    }
    gCriStmSys.refcnt++;
}

void func_02040764(void) {
    volatile CriStmSys *s = &gCriStmSys;
    s->refcnt--;
    if (s->refcnt != 0) {
        return;
    }
    __clear(gCriStm, sizeof(gCriStm));
}

Adx gCriDrv[4];
