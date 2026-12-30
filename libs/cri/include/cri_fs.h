#ifndef CRI_FS_H
#define CRI_FS_H

#include "cri_file_obj.h"
#include "cri_state.h"

int CriGetVBlankThreadDone(void);
void CriSetVBlankThreadDone(void);
void CriClearVBlankThreadDone(void);
int CriThreadExecVBlank(int unused);
void CriCallIdleStartHook(void);
void CriCallIdleEndHook(void);
void RnaAddRef(void);
void RnaReleaseRef(void);
void RnaSetMsgCallback(void (*fn)(int, char *), int arg);
Ch *RnaAlloc(CriVObj **srcs, int count, char *buf);
void RnaDealloc(Ch *rna);
void RnaSetTransfer(Ch *rna, int enabled);
void RnaSetSndOutStarted(Ch *rna, int started);
int RnaGetFilledSamples(Ch *rna);
int RnaGetSpaceSamples(Ch *rna);
int RnaGetState(Ch *rna);
void RnaAdvanceAll(void);
void RnaSetNumChannels(Ch *rna, int numChannels);
void RnaSetSampleRate(Ch *rna, int rate);
void RnaSetVolume(Ch *rna, int volume);
void RnaSetPan(Ch *rna, int idx, int pan);
void RnaSetOutputBits(Ch *rna, int outputBits);
void RnaSetEndOfData(Ch *rna);
int RnaGetStatePause(Ch *rna);
void RnaSetPause(Ch *rna, int paused);
void RnaNopSetTotalSamples(Ch *rna, int totalSamples);
int RnaNopSetHeader(Ch *rna, void *header);
void FObjCallCallback(int code, const char *msg);
const char *FObjGetDevice(void);
void FObjInitAll(void);
void FObjBuildPath(char *dst, char *src);
int FObjParseNitroPath(char *path, FSFile **file, int *base, int *size);

#endif
