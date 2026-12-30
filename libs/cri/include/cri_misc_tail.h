#ifndef CRI_MISC_TAIL_H
#define CRI_MISC_TAIL_H

#include "cri_stm.h"

typedef char *va_list;

void AdxNopDeallocStmHook(void *obj);
void CriNopSetMsgCallback(void (*fn)(int, const char *), int arg);
void AdxNopAttachHookStm(void *obj, Stm *stm);
void AdxNopStopStmHook(void *obj);
void CriNopExecMainThrd(void);
int *CriSetCrwVersionPtr(void);
char *CriCopyString(char *dst, int size, const char *src);
char *CriCopyStringN(char *dst, int size, const char *src, int count);
char *CriAppendString(char *dst, int size, const char *src);
char *CriAppendStringN(char *dst, int size, const char *src, int count);
int CriFormatString(char *buf, int unused, const char *fmt, ...);
int CriFormatStringV(char *buf, int unused, const char *fmt, va_list ap);
void CriCrossFadeResizeSamples(short *src, int srcCount, short *dst, int dstCount);
void CriMpaGetAllocTable(void **table, int *bytes);
void CriMpaGetScaleTable(void **table, int *bytes);

#endif
