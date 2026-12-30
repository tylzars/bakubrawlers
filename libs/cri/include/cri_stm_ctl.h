#ifndef CRI_STM_CTL_H
#define CRI_STM_CTL_H

#include "cri_sj.h"
#include "cri_stm.h"

void StmSetReadEnd(Stm *stm, int sector);
void StmAdvanceAll(void);
void StmAdvanceDevs(void);
void StmNopAdvanceHook(void);
int StmSetReadLimits(Stm *stm, int threshold, int maxBytes);
void StmLockEnter(void);
void StmLockLeave(void);
void StmEnterApi(void);
void StmLeaveApi(void);

#endif
