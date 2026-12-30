#ifndef CRI_STM_C_H
#define CRI_STM_C_H

#include "cri_state.h"
#include "cri_sj.h"
#include "cri_adx_player.h"

typedef struct CriStm {
    signed char used;          /* 0x00 */
    signed char state;         /* 0x01 */
    signed char nch;           /* 0x02 */
    signed char flag;          /* 0x03 */
    CriObj *obj;            /* 0x04 */
    CriVObj *src;              /* 0x08 */
    CriVObj *ch[2];            /* 0x0c */
    CriSpan in;                /* 0x14 */
    CriSpan chb[2];            /* 0x1c */
    int i2c, i30, i34, i38, i3c, i40, i44;
    void (*cb48)(void *);         /* 0x48 */
    void *arg4c;
    int i50, i54;
    void (*cb58)(int, int, void *, int);   /* 0x58 */
    int arg5c;
    char buf60[0x40];
    int ia0, ia4, ia8, iac;
    int pad_b0;
} CriStm;                      /* 0xb4 */

typedef struct CriStmSys {
    void (*post)(int);
    int preArg;
    void (*pre)(int);
    int refcnt;
    int postArg;
} CriStmSys;

CriStm *CriStmAlloc(CriVObj *owner, int nch, CriVObj **srcs);
void CriStmDealloc(CriStm *s);
int CriStmGetState(CriStm *s);
void CriStmSetSrc(CriStm *s, CriVObj *v);
void func_02040964(CriStm *s, int v);
void func_02040978(CriStm *s);
void CriStmStart(CriStm *s);
void CriStmStop(CriStm *s);
void CriStmAdvance(CriStm *s);
void CriStmAdvanceAll(void);
int func_020416b0(CriStm *s);
void func_020416c8(CriStm *s, int v);
int func_020416b8(CriStm *s);
void func_020416c0(CriStm *s, int v);
void CriStmSetEndCallback(CriStm *s, void (*cb)(void *), void *arg);
void CriStmSetEnd(CriStm *s, int v);
void func_020416e4(CriStm *s, int v);
void func_020416ec(CriStm *s, int v);
int func_020416f4(CriStm *s);
int func_02041704(CriStm *s);
int func_02041714(CriStm *s);
int func_02041724(CriStm *s);
int func_02041734(CriStm *s);

#endif
