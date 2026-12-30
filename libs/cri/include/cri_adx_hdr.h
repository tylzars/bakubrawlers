#ifndef CRI_ADX_HDR_H
#define CRI_ADX_HDR_H

#include "cri_adx_player.h"

void CriAdxComputeCoefs(int cutoffHz, int sampleRate, short *coef1, short *coef2);
int FindHalfword0x80(unsigned char *data, int len, short *out);
int CriAdxReadBasicInfo(unsigned char *data, int len, short *dataOffset, signed char *encodingType,
                        signed char *bitsPerSample, signed char *blockSize, signed char *numChannels, int *rate,
                        int *total, int *blockSamples);
int CriAdxReadCutoffHz(unsigned char *data, int len, short *cutoffHz);
int CriAdxReadVersionAndKeyType(unsigned char *data, int len, unsigned char *version, unsigned char *keyType);
int CriAdxReadHistory(unsigned char *data, int len, short *hist1, short *hist2);
int CriAdxReadLoopInfo(unsigned char *data, int len, int *loopWord, short *numLoops, short *entryWord,
                       int *loopStartSample, int *loopStartByte, int *loopEndSample, int *loopEndByte);
int CriAdxReadAinf(unsigned char *data, int len, int *ainfLength, signed char *ainfData, short *defaultVolume,
                   short *defaultPan);
int CriAdxReadFooterSize(unsigned char *data, int len, short *size);

#endif
