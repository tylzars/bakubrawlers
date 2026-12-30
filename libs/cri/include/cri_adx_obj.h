#ifndef CRI_ADX_OBJ_H
#define CRI_ADX_OBJ_H

#include "cri_adx.h"

Adx *AdxAlloc(int nch, char *buf, int size);
Adx *AdxAllocNch1(char *buf, int size);
void AdxDealloc(Adx *adx);
void AdxDeallocAll(void);
void AdxStart(Adx *adx, CriVObj *source);
void AdxStartFile(Adx *adx, char *name, int openArg, int startSector, int sectorCount);
void AdxStop(Adx *adx);
int AdxGetState(Adx *adx);
int AdxGetNumChannels(Adx *adx);
void AdxSetPan(Adx *adx, int channel, int pan);
void AdxSetVolume(Adx *adx, int volume);
int AdxGetVolume(Adx *adx);

#endif
