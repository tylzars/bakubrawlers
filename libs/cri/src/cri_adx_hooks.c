/* CRI middleware callback thunks (precede cri_adx_player.c). */
#include "cri_adx_hooks.h"
#include "cri_obj_b.h"
void (*data_02215898)(int, int) = 0;
void (*data_02215894)(int, int) = 0;
void (*data_02215890)(int) = 0;
void (*data_0221589c)(int) = 0;

void func_0203de40(CriObj *o, int a)
{
    if (o->ib4 != 0) {
        data_02215898(o->ib4, a);
    }
}

void func_0203de64(CriObj *o, int v)
{
    if (o->ib4 != 0) {
        data_02215894(o->ib4, v);
    }
    o->pad_b8[0] = v;
    o->pad_b8[1] = v / 96;
}

void func_0203deac(int a)
{
    data_0221589c(a);
}

void func_0203dec4(CriObj *o)
{
    if (o->ib4 != 0) {
        data_02215890(o->ib4);
    }
}
