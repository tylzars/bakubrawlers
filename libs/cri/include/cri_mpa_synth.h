#ifndef CRI_MPA_SYNTH_H
#define CRI_MPA_SYNTH_H

#include "cri_mpa_l2.h"

typedef struct MpSyn {
    signed char used;            /* 0x00 */
    char pad1[3];
    int pos[2];                  /* 0x04 */
    short *mCosTable;                  /* 0x0c */
    short *mWindow;                 /* 0x10 */
    short buf[2][1024];          /* 0x14 */
} MpSyn;                         /* 0x814 */

typedef struct MpTab {
    int count;                   /* 0x00 */
    char *mWindowCopy;              /* 0x04 */
    char *mCosTableCopy;               /* 0x08 */
    int ready;                   /* 0x0c */
} MpTab;

void CriMpSynSynthesize(MpSyn *synth, short *input, int channel, short *output);
void CriAhxSetAllocTable(QEnt (*table)[16], int size);
void CriMpSynSetCosTableSrc(char *table);
void CriMpSynSetWindowSrc(char *table);
void CriMpSynAddRef(void);
void CriMpSynReleaseRef(void);
MpSyn *CriMpSynCreate(void *work, int size);
void CriMpSynDestroy(MpSyn *synth);

#endif
