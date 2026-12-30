#ifndef CRI_ADX_CTRL_H
#define CRI_ADX_CTRL_H

#include "cri_sj.h"
#include "cri_adx.h"

int AdxGetVolumeInner(Adx *adx);
void AdxSetUseHeaderLevels(Adx *adx, int useHeader);
void AdxSetExecRate(int rate);
void AdxAdvanceAll(void);
void AdxPause(Adx *adx, int paused);
int AdxGetStatePause(Adx *adx);
void AdxNopSetPair(Adx *adx, int first, int second);
void AdxNopGetPair(Adx *adx, int *first, int *second);
void AdxSetLoopFlag(Adx *adx, int loop);
void AdxSetChainFlagInner(Adx *adx, int chain);
void AdxSetChainFlag(Adx *adx, int chain);
void AdxStartAfs(Adx *adx, int part, int fileNo);
void AdxRequestStartFileRange(Adx *adx, const char *name, int startSector, int sectorCount);
void AdxRequestStartFile(Adx *adx, const char *name);
void AdxStartBuf(Adx *adx, char *buf, int size);
void AdxStartHdrEntry(Adx *adx, Hdr *header, int idx);
void AdxTrapLoopStart(void *arg);
void AdxReadEndCallback(void *arg);
void AdxApplyPan(Adx *adx);

#endif
