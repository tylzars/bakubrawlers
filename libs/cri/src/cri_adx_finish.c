/* CRI middleware shutdown sequence and error hooks, 0x0204035c-0x0204046c */
#include "cri_state.h"

extern void SendErr(const char *);
extern void func_0203edbc(void);
extern void func_0203edc0(void);
extern void func_0203eda4(void);
extern void func_0203edb0(void);
extern void func_020426bc(void);
extern void StmAdvanceAll(void);
extern void func_02051510(void);
extern void func_020426dc(void);
extern void func_020406b0(void);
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
    func_020426bc();
    data_02215db4 = 4;
    StmAdvanceAll();
    data_02215db4 = 5;
    func_02051510();
    data_02215db4 = 6;
    StmAdvanceAll();
    data_02215db4 = 7;
    func_020426bc();
    data_02215db4 = 9;
    func_020426dc();
    data_02215db4 = 0;
    if (sFinishDoneFunc != 0) {
        sFinishDoneFunc(sFinishDoneArg);
    }
}

void func_0204043c(int unused, const char *msg) {
    SendErr(msg);
}

void func_0204044c(int unused, const char *msg) {
    SendErr(msg);
}

int func_0204045c(void) {
    func_020406b0();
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
