#ifndef CRI_STM_CTL_H
#define CRI_STM_CTL_H

#include "cri_sj.h"
#include "cri_stm.h"

void StmSetReadEnd(Stm *s, int v);
void StmAdvanceAll(void);
void func_020426bc(void);
void func_020426dc(void);
int func_020426e0(Stm *s, int a, int b);
void StmLockEnter(void);
void StmLockLeave(void);
void func_02042748(void);
void func_02042754(void);

#endif
