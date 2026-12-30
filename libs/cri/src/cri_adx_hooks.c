/* CRI middleware callback thunks (precede cri_adx_player.c). */
#include "cri_adx_hooks.h"
#include "cri_obj_b.h"
void (*data_02215898)(CriPlay *, CriVObj *) = 0;
void (*data_02215894)(CriPlay *, int) = 0;
void (*data_02215890)(CriPlay *) = 0;
void (*data_0221589c)(CriObj *) = 0;

void func_0203de40(CriObj *o, CriVObj *src)
{
    if (o->mAhx != 0) {
        data_02215898(o->mAhx, src);
    }
}

void func_0203de64(CriObj *o, int v)
{
    if (o->mAhx != 0) {
        data_02215894(o->mAhx, v);
    }
    o->mMaxSamples = v;
    o->nstep = v / 96;
}

void func_0203deac(CriObj *o)
{
    data_0221589c(o);
}

void func_0203dec4(CriObj *o)
{
    if (o->mAhx != 0) {
        data_02215890(o->mAhx);
    }
}
