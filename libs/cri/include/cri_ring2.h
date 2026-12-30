#ifndef CRI_RING2_H
#define CRI_RING2_H

#include "cri_state.h"
#include "cri_sj.h"
#include "cri_ring.h"

void CriRingCommitSpan(CriRing *ring, int mode, CriSpan *span);
void CriRingPutBackSpan(CriRing *ring, int mode, CriSpan *span);
int CriRingCanGet(CriRing *ring, int mode, int max, int *out);
void *CriRingGetBuf(void *ring);
int CriRingGetSize(void *ring);
int CriRingGetExtra(void *ring);
void CriSjSendText(const char *msg);
void CriBufPoolAddRef(void);
void CriBufPoolReleaseRef(void);
void *CriBufAlloc(char *buf, int size);
void CriSjLockAddRef(void);
void CriSjLockReleaseRef(void);
void CriSjLockEnter(void);
void CriSjLockLeave(void);
void CriPool3AddRef(void);

#endif
