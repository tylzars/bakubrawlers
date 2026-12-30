#ifndef CRI_ERR_H
#define CRI_ERR_H

#include "cri_state.h"
#include "cri_sj.h"

typedef void (*CriCb)(void *);
typedef void (*CriCb2)(void *, void *);

void CriPool3AddRefNoLock(void);
void CriPool3ReleaseRef(void);
void CriSplitSpan(CriSpan *in, int limit, CriSpan *head, CriSpan *tail);
void CriLockEnter1(void);
void CriLockLeave1(void);
void CriLockEnter3(void);
void CriLockLeave3(void);
void CriSendFormattedText(const char *fmt, ...);
void CriSendText(const char *msg);
int CriFuncTableAdd(int svType, void *func, void *arg, void *name);
void CriFuncTableRemove(int svType, int slot);
void CriFuncTableSet(int svType, int slot, void *func, void *arg, void *name);
void CriSetTextCallback(CriCb2 func, void *arg);
void CriSetLockEnterHook(CriCb func, void *arg);
void CriSetLockLeaveHook(CriCb func, void *arg);
int CriFuncTableRun0(void);
int CriFuncTableRun1(void);
int CriFuncTableRun2(void);
int CriFuncTableRun3(void);
int CriFuncTableRun4(void);
int CriFuncTableRun5(void);
int CriFuncTableRun6(void);
int CriFuncTableRun7(void);
void CriSvmAddRef(void);
void CriSvmReleaseRef(void);
int CriTrySetFlag(int *flag);
void CriDevSendText(char *msg);
void CriDevTableAddAndSetCallback(const char *devName, void *(*getDevice)(void), int unused);
void *CriDevTableFind(const char *name);
void CriStrToUpper(char *str);

#endif
