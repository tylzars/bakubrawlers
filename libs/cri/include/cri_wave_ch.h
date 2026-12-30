#ifndef CRI_WAVE_CH_H
#define CRI_WAVE_CH_H

#include "cri_state.h"
#include "cri_sj.h"

void ChAddRef(void);
void ChReleaseRef(void);
void ChSetChannelIds(void *ids, int count);
Ch *ChAlloc(CriVObj **srcs, int numSources, char *work);
void ChDealloc(Ch *chan);
void ChNopDeallocHook(Ch *a);
void ChSetTransfer(Ch *chan, int enable);
void ChSetSndOutStarted(Ch *chan, int started);
int ChGetFilledSamples(Ch *chan);
int ChGetSpaceSamples(Ch *chan);
int ChGetState(Ch *chan);
void ChAdvanceAll(void);
void ChSetNumChannels(Ch *chan, int numChannels);
void ChSetSampleRate(Ch *chan, int rate);
void ChSetVolume(Ch *chan, int volume);
void ChSetPan(Ch *chan, int channel, int pan);
void ChSetOutputBits(Ch *chan, int bits);
void ChSetEndOfData(Ch *chan);
int ChGetStatePause(Ch *chan);

#endif
