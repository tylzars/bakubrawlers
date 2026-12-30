#ifndef CRI_SLOT_H
#define CRI_SLOT_H

#include "cri_adx.h"

typedef struct CriSlot {
    int used; /* 0x00 */
    int idx; /* 0x04 */
    int i8; /* 0x08 */
    int state; /* 0x0c */
    int result; /* 0x10 */
    int mode; /* 0x14 */
    unsigned char *a18;
    int a1c;
    short *a20, *a24;
    union {
        short s[4];
        signed char b[8];
    } u28; /* 0x28 */
    short s30, s32, s34, s36, s38;
    short pad3a;
} CriSlot;

void AdxAdvance(Adx *p);
void CriSlotClearAll(void);
CriSlot *CriSlotAlloc(void);
void func_02044790(CriSlot *p, int a, int b);
void func_020447ac(CriSlot *p, short *a, short *b);
void func_020447d0(CriSlot *p, short *a, short *b);
void func_020447f4(CriSlot *p, int a, int b, int c);
void func_02044804(CriSlot *p, short *a, short *b, short *c);
void CriSlotDealloc(CriSlot *p);
int CriSlotGetState(CriSlot *p);
int CriSlotSetupMode1(CriSlot *p, unsigned char *a, int b, short *c, short *d);
int CriSlotSetupMode2(CriSlot *p, unsigned char *a, int b, short *c, short *d);
void CriSlotStart(CriSlot *p);
void CriSlotStop(CriSlot *p);
void func_020448fc(CriSlot *p);
int CriSlotGetResult(CriSlot *p);
void CriSlotRun(CriSlot *p);

#endif
