#ifndef CRI_FADER_H
#define CRI_FADER_H

/* CRI audio: the fader (cri_fade_grp.c) */
typedef struct PoolObj PoolObj;
typedef void (*PoolObjCb)(PoolObj *, int);

typedef struct CriFader {
    signed char st;                   /* 0x00 */
    int i4, i8, ic, i10, i14;
    signed char curve;                /* 0x18 */
    int i1c, i20, i24, i28;
    PoolObjCb cb1;                    /* 0x2c */
    PoolObj *a1;
    int b1;
    PoolObjCb cb2;                    /* 0x38 */
    PoolObj *a2;
    int b2;
} CriFader;                           /* 0x44 */

CriFader *CriFaderCreate(void *work, unsigned size);
void func_020506e0(CriFader *f);
int CriFaderGetState(CriFader *f);
int CriFaderGetValue(CriFader *f);
void CriFaderSetValue(CriFader *f, int v);
void CriFaderStart(CriFader *f, int a, int b, int c, int d);
void CriFaderSkipToEnd(CriFader *f);
void CriFaderAdvance(CriFader *f);
void CriFaderSetRampStartCallback(CriFader *f, PoolObjCb cb, PoolObj *a, int b);
void CriFaderSetEndCallback(CriFader *f, PoolObjCb cb, PoolObj *a, int b);
void CriFaderReset(CriFader *f);
int CriFaderComputeIncrement(CriFader *f, int a, int b, int c);
int CriFaderCallRampStartCallback(CriFader *f);
int CriFaderCallEndCallback(CriFader *f);
int CriFaderLinearToValue(CriFader *f, int x);
int CriFaderValueToLinear(CriFader *f, int x);

#endif
