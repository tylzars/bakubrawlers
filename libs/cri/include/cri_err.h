#ifndef CRI_ERR_H
#define CRI_ERR_H

#include "cri_state.h"
#include "cri_sj.h"

typedef void (*CriCb)(void *);
typedef void (*CriCb2)(void *, void *);

void func_02045f90(void);
void func_02045fe8(void);
void CriSplitSpan(CriSpan *in, int limit, CriSpan *a, CriSpan *b);
void CriLockEnter1(void);
void CriLockLeave1(void);
void CriLockEnter3(void);
void CriLockLeave3(void);
void CriSendFormattedText(const char *fmt, ...);
void CriSendText(const char *msg);
int CriFuncTableAdd(int a, void *b, void *c, void *d);
void CriFuncTableRemove(int a, int b);
void CriFuncTableSet(int a, int b, void *c, void *d, void *e);
void CriSetTextCallback(CriCb2 f, void *arg);
void CriSetLockEnterHook(CriCb f, void *arg);
void CriSetLockLeaveHook(CriCb f, void *arg);
int CriFuncTableRun0(void);
int CriFuncTableRun1(void);
int CriFuncTableRun2(void);
int CriFuncTableRun3(void);
int CriFuncTableRun4(void);
int CriFuncTableRun5(void);
int CriFuncTableRun6(void);
int CriFuncTableRun7(void);
void func_0204668c(void);
void func_020466bc(void);
int CriTrySetFlag(int *p);
void CriDevSendText(char *a);
void CriDevTableAddAndSetCallback(const char *a, void *(*f)(void), int unused);
void *CriDevTableFind(const char *s);
void CriStrToUpper(char *s);

#endif
