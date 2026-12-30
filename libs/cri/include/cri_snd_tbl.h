#ifndef CRI_SND_TBL_H
#define CRI_SND_TBL_H

#include "cri_types.h"

typedef struct SndGlob {
    int i00;
    int cnt;        /* 0x04: table init done */
    int i08;
    int i0c;
    int users;      /* 0x10: init refcount */
} SndGlob;

int func_0204ab20(int unused, int *out);
int func_0204acac(s16 *a, s16 *b, s16 *c);
void func_0204ad00(int v);
void func_0204ad34(void);
void func_0204ad64(void);

#endif
