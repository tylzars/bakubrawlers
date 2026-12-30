#ifndef CRI_ADX_OBJ_H
#define CRI_ADX_OBJ_H

#include "cri_adx.h"

Adx *AdxAlloc(int a, char *b, int c);
Adx *AdxAllocNch1(char *a, int b);
void AdxDealloc(Adx *o);
void AdxDeallocAll(void);
void AdxStart(Adx *o, CriVObj *v);
void AdxStartFile(Adx *o, char *a, int b, int c, int d);
void AdxStop(Adx *o);
int AdxGetState(Adx *o);
int func_02042fdc(Adx *o);
void func_0204303c(Adx *o, int ch, int vol);
void func_02043188(Adx *o, int v);
int func_020431fc(Adx *o);

#endif
