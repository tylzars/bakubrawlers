#ifndef CRI_FADE_GRP_H
#define CRI_FADE_GRP_H

#include "cri_adx_vobj.h"

/* the fades of a PoolObj (cri_fade_grp.c) */
Adx *PoolObjGetAixp(PoolObj *obj, int track);
void CriFadeGrpAddVolumeOffset(PoolObj *obj, int offset);
void CriFadeGrpClearVolumeOffset(PoolObj *obj);
void CriFadeGrpAdvance(PoolObj *obj);
void CriFadeGrpReset(PoolObj *obj);
void CriFadeGrpStart(PoolObj *obj, CriStartReq *req);
void CriFadeGrpStartCurrent(PoolObj *obj, CriStartReq *req);
void CriFadeGrpStartFadeIn(PoolObj *obj, PoolEnt *entry, int delay, int endAction);
void CriFadeGrpStartFadeOut(PoolObj *obj, PoolEnt *entry, int delay, int endAction);
void CriFadeGrpStartVolumeFade(PoolObj *obj, PoolEnt *entry, int delay, int endAction, int volume);
void CriFadeGrpSetState(PoolObj *obj, int state);
void CriFadeGrpRunEndAction(PoolObj *obj, PoolEnt *entry);
void CriFadeGrpSwitchCurrent(PoolObj *obj);
void CriFadeGrpAdvanceFaders(PoolObj *obj);
void CriFadeGrpCheckFadeEnd(PoolObj *obj);
void CriFadeGrpSendValue(PoolObj *obj, PoolEnt *entry);
int CriFadeGrpNoFaderRunning(PoolObj *obj);
void CriFadeGrpCallCallback(PoolObj *obj, int event);

#endif
