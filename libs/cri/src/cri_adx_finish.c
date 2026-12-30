/* CRI middleware shutdown sequence and error hooks */
#include "cri_state.h"
#include "cri_adx_finish.h"
#include "cri_adx_err.h"
#include "cri_adx_buf.h"
#include "cri_adx_vol.h"
#include "cri_init.h"
#include "cri_stm_ctl.h"

extern void func_02040370(void);

int sFinishDoneArg;
void (*sFinishDoneFunc)(int);
int sFinishStartArg;
void (*sFinishStartFunc)(int);
int sFinishUnusedArg;
int data_02215db4;

void func_0204035c(void) {
    func_0203edbc();
    func_02040370();
    func_0203edc0();
}

void func_02040370(void) {
    func_0203eda4();
    if (data_02215db4 != 0) {
        func_0203edb0();
        return;
    }
    data_02215db4 = 1;
    func_0203edb0();
    if (sFinishStartFunc != 0) {
        sFinishStartFunc(sFinishStartArg);
    }
    data_02215db4 = 3;
    StmAdvanceDevs();
    data_02215db4 = 4;
    StmAdvanceAll();
    data_02215db4 = 5;
    func_02051510();
    data_02215db4 = 6;
    StmAdvanceAll();
    data_02215db4 = 7;
    StmAdvanceDevs();
    data_02215db4 = 9;
    StmNopAdvanceHook();
    data_02215db4 = 0;
    if (sFinishDoneFunc != 0) {
        sFinishDoneFunc(sFinishDoneArg);
    }
}

void func_0204043c(int unused, char *msg) {
    SendErr(msg);
}

void func_0204044c(int unused, const char *msg) {
    SendErr(msg);
}

int func_0204045c(void) {
    AdxExecMainThrd();
    return 0;
}

// Nothing in the game calls the two setters, so the linker drops them; no code that is left writes the callbacks.
void SetFinishStartCallback(void (*func)(int), int arg) {
    sFinishStartFunc = func;
    sFinishStartArg = arg;
}

void SetFinishDoneCallback(void (*func)(int), int arg, int unused) {
    sFinishDoneFunc = func;
    sFinishDoneArg = arg;
    sFinishUnusedArg = unused;
}
