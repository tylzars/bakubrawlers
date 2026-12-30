/* CRI middleware callback thunks (precede cri_adx_player.c). */
#include "cri_adx_hooks.h"
#include "cri_obj_b.h"
void (*gCriAhxSetSrcCallback)(CriPlay *, CriVObj *) = 0;
void (*gCriAhxSetMaxSamplesCallback)(CriPlay *, int) = 0;
void (*gCriAhxSetInputEndCallback)(CriPlay *) = 0;
void (*gCriAhxAdvanceCallback)(CriObj *) = 0;

void CriObjSetAhxSrc(CriObj *obj, CriVObj *src) {
    if (obj->mAhx != 0) {
        gCriAhxSetSrcCallback(obj->mAhx, src);
    }
}

void CriObjSetMaxSamples(CriObj *obj, int maxSamples) {
    if (obj->mAhx != 0) {
        gCriAhxSetMaxSamplesCallback(obj->mAhx, maxSamples);
    }
    obj->mMaxSamples = maxSamples;
    obj->nstep = maxSamples / 96;
}

void CriObjAdvanceAhx(CriObj *obj) {
    gCriAhxAdvanceCallback(obj);
}

void CriObjSetAhxInputEnd(CriObj *obj) {
    if (obj->mAhx != 0) {
        gCriAhxSetInputEndCallback(obj->mAhx);
    }
}
