#ifndef CRI_ADX_PLAYER_H
#define CRI_ADX_PLAYER_H

typedef struct CriObj CriObj;

/* the two callbacks of a CriObj: where the next decode goes, and how much was decoded */
typedef int (*CriObjPrepareCb)(void *arg, int *a, int *b, int *c);
typedef void (*CriObjDoneCb)(void *arg, int a, int b);

int CriObjGetIgnoreErrors(void);
void CriObjInitAll(void);
CriObj *CriObjAlloc(int nch, short *buf, int samples, int stride);
void CriObjDealloc(CriObj *obj);
void CriObjApplyDefaultFormat(CriObj *obj);
int CriObjDecodeHeader(CriObj *obj, unsigned char *data, int len);
int CriObjDecodeHeaderAdx(CriObj *obj, unsigned char *input, int length);
void CriObjSetPrepareCallback(CriObj *obj, CriObjPrepareCb callback, void *arg);
int CriObjGetPcmBuf(CriObj *obj);
int CriObjGetFormat(CriObj *obj);
int CriObjGetSampleRate(CriObj *obj);
int CriObjGetNumChannels(CriObj *obj);
int CriObjGetBitsPerSample(CriObj *obj);
int CriObjGetOutputBits(CriObj *obj);
int CriObjGetBlockSamples(CriObj *obj);
int CriObjGetTotalSamples(CriObj *obj);
int CriObjGetNumLoops(CriObj *obj);
int CriObjGetLoopStartSample(CriObj *obj);
int CriObjGetLoopStartByte(CriObj *obj);
int CriObjGetLoopEndSample(CriObj *obj);
int CriObjGetLoopEndByte(CriObj *obj);
int CriObjGetAinfLength(CriObj *obj);
int CriObjGetDefaultVolume(CriObj *obj);
int CriObjGetDefaultPan(CriObj *obj, int channel);
void CriObjSaveSlotValues(CriObj *obj);
void CriObjRestoreSlotValues(CriObj *obj);
int CriObjGetState(CriObj *obj);
void CriObjSetInput(CriObj *obj, void *data, int len);
void StartCriObj(CriObj *obj);
void StopCriObj(CriObj *obj);
void CriObjClearDecodeDone(CriObj *obj);
int CriObjGetDecodedBytes(CriObj *obj);
int CriObjGetDecodedSamples(CriObj *obj);

#endif
