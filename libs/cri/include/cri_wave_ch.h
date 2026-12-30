#ifndef CRI_WAVE_CH_H
#define CRI_WAVE_CH_H

#include "cri_state.h"
#include "cri_sj.h"

void func_02048304(void);
void func_02048398(void);
void ChSetChannelIds(void *p, int n);
Ch *ChAlloc(CriVObj **srcs, int n, char *a2);
void ChDealloc(Ch *c);
void func_02048718(Ch *a);
void func_0204871c(Ch *c, int m);
void ChSetSndOutStarted(Ch *c, int m);
int ChGetFilledSamples(Ch *c);
int ChGetSpaceSamples(Ch *c);
int func_02048930(Ch *c);
void ChAdvanceAll(void);
void func_02048f2c(Ch *c, int v);
void func_02048f38(Ch *c, int rate);
void ChSetVolume(Ch *c, int v);
void func_02049088(Ch *c, int idx, int v);
void func_02049118(Ch *c, int v);
void func_02049124(Ch *c);
int func_02049138(Ch *c);

#endif
