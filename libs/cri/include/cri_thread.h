#ifndef CRI_THREAD_H
#define CRI_THREAD_H

#include "cri_state.h"
typedef struct CriCfg {
    int prio0, prio1, prio2;    /* 0x00, 0x04, 0x08 */
    void *stk0;                 /* 0x0c */
    void *stk1;                 /* 0x10 */
    void *stk2;                 /* 0x14 */
    int size0, size1, size2;    /* 0x18, 0x1c, 0x20 */
} CriCfg;

void func_0204713c(void);
void func_020471d0(void);
void func_02047224(void);
void func_02047230(void);
void func_0204723c(void);
void func_02047408(void *f, void *arg);
int func_02047414(unsigned mode, CriCfg *cfg);
int func_02047680(void);
int CriStopThreads(void);
int func_02047798(void);

#endif
