#ifndef CRI_MPA_SYNTH_H
#define CRI_MPA_SYNTH_H

#include "cri_mpa_l2.h"

typedef struct MpSyn {
    signed char used;            /* 0x00 */
    char pad1[3];
    int pos[2];                  /* 0x04 */
    short *win;                  /* 0x0c */
    short *coef;                 /* 0x10 */
    short buf[2][1024];          /* 0x14 */
} MpSyn;                         /* 0x814 */

typedef struct MpTab {
    int count;                   /* 0x00 */
    char *coefCopy;              /* 0x04 */
    char *winCopy;               /* 0x08 */
    int ready;                   /* 0x0c */
} MpTab;

void func_0204d78c(MpSyn *s, short *in, int ch, short *out);
void func_0204d95c(QEnt (*v)[16], int size);
void func_0204d814(char *p);
void func_0204d824(char *p);
void func_0204d834(void);
void func_0204d8e4(void);
MpSyn *func_0204d8fc(void *work, int size);
void func_0204d944(MpSyn *o);

#endif
