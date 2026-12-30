/* CRI middleware file-system server round and error hooks */
#include "cri_state.h"
#include "cri_adx_finish.h"
#include "cri_adx_err.h"
#include "cri_adx_buf.h"
#include "cri_adx_vol.h"
#include "cri_init.h"
#include "cri_stm_ctl.h"

extern void CriExecFsServerInner(void);

int sFsServerDoneArg;
void (*sFsServerDoneFunc)(int);
int sFsServerStartArg;
void (*sFsServerStartFunc)(int);
int sFsServerUnusedArg;
int gCriFsServerStage;

void CriExecFsServer(void) {
    CriAdxApiEnter();
    CriExecFsServerInner();
    CriAdxApiLeave();
}

void CriExecFsServerInner(void) {
    CriAdxLockEnter();
    if (gCriFsServerStage != 0) {
        CriAdxLockLeave();
        return;
    }
    gCriFsServerStage = 1;
    CriAdxLockLeave();
    if (sFsServerStartFunc != 0) {
        sFsServerStartFunc(sFsServerStartArg);
    }
    gCriFsServerStage = 3;
    StmAdvanceDevs();
    gCriFsServerStage = 4;
    StmAdvanceAll();
    gCriFsServerStage = 5;
    CriNopFsServerHook();
    gCriFsServerStage = 6;
    StmAdvanceAll();
    gCriFsServerStage = 7;
    StmAdvanceDevs();
    gCriFsServerStage = 9;
    StmNopAdvanceHook();
    gCriFsServerStage = 0;
    if (sFsServerDoneFunc != 0) {
        sFsServerDoneFunc(sFsServerDoneArg);
    }
}

void CriForwardRnaErr(int unused, char *msg) {
    SendErr(msg);
}

void CriForwardErr(int unused, const char *msg) {
    SendErr(msg);
}

int AdxExecMainThrdCallback(void) {
    AdxExecMainThrd();
    return 0;
}

// Nothing in the game calls the two setters, so the linker drops them; no code that is left writes the callbacks.
void CriSetFsServerStartCallback(void (*func)(int), int arg) {
    sFsServerStartFunc = func;
    sFsServerStartArg = arg;
}

void CriSetFsServerDoneCallback(void (*func)(int), int arg, int unused) {
    sFsServerDoneFunc = func;
    sFsServerDoneArg = arg;
    sFsServerUnusedArg = unused;
}
