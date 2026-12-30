#ifndef CRI_FADE_GRP_H
#define CRI_FADE_GRP_H

#include "cri_adx_vobj.h"

/* the fades of a PoolObj (cri_fade_grp.c) */
Adx *func_0204fc00(PoolObj *g, int i);
void func_0204fc64(PoolObj *g, int v);
void func_0204fc7c(PoolObj *g);
void CriFadeGrpAdvance(PoolObj *g);
void CriFadeGrpReset(PoolObj *g);
void func_0204fe20(PoolObj *g, CriStartReq *req);
void func_0204ffc8(PoolObj *g, CriStartReq *req);
void func_02050080(PoolObj *g, PoolEnt *s, int a, int b);
void func_0205012c(PoolObj *g, PoolEnt *s, int a, int b);
void func_02050268(PoolObj *g, PoolEnt *s, int a, int b, int t);
void CriFadeGrpSetState(PoolObj *g, int v);
void func_020502f0(PoolObj *g, PoolEnt *s);
void func_02050390(PoolObj *g);
void func_02050414(PoolObj *g);
void func_020504c4(PoolObj *g);
void CriFadeGrpSendValue(PoolObj *g, PoolEnt *s);
int CriFadeGrpNoFaderRunning(PoolObj *g);
void CriFadeGrpCallCallback(PoolObj *g, int ev);

#endif
