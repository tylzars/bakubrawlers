#ifndef CRI_SND_TBL_H
#define CRI_SND_TBL_H

#include "cri_types.h"
#include "cri_mpa_l2.h"

typedef struct SndGlob {
    int i00;
    int mKeyInitCount; /* 0x04 */
    int i08;
    int *mScaleTable;  /* 0x0c */
    int mRefCount;     /* 0x10 */
} SndGlob;

int CriSndGetAllocTable(int unused, QEnt (**out)[16]);
int CriSndKeyGenerateDefault(s16 *key1, s16 *key2, s16 *key3);
void CriSndSetAllocTableInner(QEnt (*tbl)[16]);
void CriSndSetAllocTable(QEnt (*tbl)[16]);
void CriSndSetScaleTable(int *tbl, int size);
void CriSndSetCosTable(char *tbl, int size);
void CriSndSetWindowTable(char *tbl, int size);
void CriSndAddRef(void);
void CriSndReleaseRef(void);

#endif
