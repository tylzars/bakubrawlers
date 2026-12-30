#ifndef CRI_MISC_TAIL_H
#define CRI_MISC_TAIL_H

#include "cri_stm.h"

typedef char *va_list;

void func_02051528(void *o);
void func_0205152c(void (*fn)(int, const char *), int arg);
void func_02051534(void *o, Stm *stm);
void func_02051538(void *o);
void func_0205153c(void);
int *func_02051540(void);
char *CriCopyString(char *a, int b, const char *c);
char *CriCopyStringN(char *a, int b, const char *c, int d);
char *CriAppendString(char *a, int b, const char *c);
char *CriAppendStringN(char *a, int b, const char *c, int d);
int CriFormatString(char *buf, int unused, const char *fmt, ...);
int CriFormatStringV(char *buf, int unused, const char *fmt, va_list ap);
void CriCrossFadeResizeSamples(short *src, int n1, short *dst, int n2);
void func_020517b4(void **a, int *b);
void func_020517dc(void **a, int *b);

#endif
