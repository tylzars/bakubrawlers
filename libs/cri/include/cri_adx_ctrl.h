#ifndef CRI_ADX_CTRL_H
#define CRI_ADX_CTRL_H

#include "cri_sj.h"
#include "cri_adx.h"

int AdxGetVolumeInner(Adx *p);
void func_02043244(Adx *p, int v);
void func_0204324c(int v);
void func_0204327c(void);
void func_02043478(Adx *p, int v);
int func_020434ac(Adx *p);
void func_020434fc(Adx *p, int a, int b);
void func_02043528(Adx *p, int *a, int *b);
void func_02043378(Adx *p, int v);
void func_02043580(Adx *p, int v);
void func_0204355c(Adx *p, int v);
void func_0204359c(Adx *p, int a, int b);
void AdxRequestStartFileRange(Adx *p, const char *name, int b, int c);
void AdxRequestStartFile(Adx *p, const char *name);
void AdxStartBuf(Adx *p, char *buf, int size);
void AdxStartHdrEntry(Adx *p, Hdr *h, int idx);
void func_0204395c(void *p);
void func_02043b44(void *p);
void func_02043bd0(Adx *o);

#endif
