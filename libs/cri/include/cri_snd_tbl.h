#ifndef CRI_SND_TBL_H
#define CRI_SND_TBL_H

#include "cri_types.h"
#include "cri_mpa_l2.h"

typedef struct SndGlob {
    int i00;
    int cnt;        /* 0x04: table init done */
    int i08;
    int *i0c;       /* 0x0c, the multiplier table */
    int users;      /* 0x10: init refcount */
} SndGlob;

int func_0204ab20(int unused, QEnt (**out)[16]);
int func_0204acac(s16 *a, s16 *b, s16 *c);
void func_0204ab10(QEnt (*tbl)[16]);
void func_0204ad00(QEnt (*tbl)[16]);
void func_0204ad0c(int *tbl, int size);
void func_0204ad1c(char *tbl, int size);
void func_0204ad28(char *tbl, int size);
void func_0204ad34(void);
void func_0204ad64(void);

#endif
