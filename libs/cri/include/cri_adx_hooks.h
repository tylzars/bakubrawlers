#ifndef CRI_ADX_HOOKS_H
#define CRI_ADX_HOOKS_H

#include "cri_adx_player.h"
#include "cri_ahx_play.h"

/* set by func_0204bdfc while an AHX player is attached */
extern void (*data_02215898)(CriPlay *, CriVObj *);
extern void (*data_02215894)(CriPlay *, int);
extern void (*data_02215890)(CriPlay *);
extern void (*data_0221589c)(CriObj *);

void func_0203de40(CriObj *o, CriVObj *src);
void func_0203de64(CriObj *o, int v);
void func_0203deac(CriObj *o);
void func_0203dec4(CriObj *o);

#endif
