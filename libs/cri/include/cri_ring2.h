#ifndef CRI_RING2_H
#define CRI_RING2_H

#include "cri_state.h"
#include "cri_sj.h"
#include "cri_ring.h"

void CriRingCommitSpan(CriRing *r, int mode, CriSpan *s);
void CriRingPutBackSpan(CriRing *r, int mode, CriSpan *s);
int CriRingCanGet(CriRing *r, int mode, int max, int *out);
void *CriRingGetBuf(CriRing *r);
int CriRingGetSize(CriRing *r);
int CriRingGetExtra(CriRing *r);
void func_0204568c(const char *s);
void CriBufPoolAddRef(void);
void CriBufPoolReleaseRef(void);
CriBuf *CriBufAlloc(char *buf, int size);
void func_02045f10(void);
void func_02045f38(void);
void func_02045f60(void);
void func_02045f6c(void);
void func_02045f78(void);

#endif
