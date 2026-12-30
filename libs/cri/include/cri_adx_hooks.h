#ifndef CRI_ADX_HOOKS_H
#define CRI_ADX_HOOKS_H

#include "cri_adx_player.h"
#include "cri_ahx_play.h"

/* set by AdxAttachAhx while an AHX player is attached */
extern void (*gCriAhxSetSrcCallback)(CriPlay *, CriVObj *);
extern void (*gCriAhxSetMaxSamplesCallback)(CriPlay *, int);
extern void (*gCriAhxSetInputEndCallback)(CriPlay *);
extern void (*gCriAhxAdvanceCallback)(CriObj *);

void CriObjSetAhxSrc(CriObj *obj, CriVObj *src);
void CriObjSetMaxSamples(CriObj *obj, int maxSamples);
void CriObjAdvanceAhx(CriObj *obj);
void CriObjSetAhxInputEnd(CriObj *obj);

#endif
