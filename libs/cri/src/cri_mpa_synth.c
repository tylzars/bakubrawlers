/* CRI MPEG audio: synthesis filter driver and table setup */
#include "cri_mpa_synth.h"
#include "cri_mpa_dec.h"
#include "cri_snd_tbl.h"
#pragma dont_inline on

extern MpTab gCriMpSynTables;
extern char *gCriMpSynWindowSrc;
extern char *gCriMpSynCosTableSrc;
extern void (*gCriMpSynWindowFuncs[16])(short *, short *, short *);

extern void memset(void *, int, int);

asm void CriMpSynTransform(const short *input, const short *cosTable, short *out);

void CriMpSynCopyTables(void);

void CriMpSynSynthesize(MpSyn *synth, short *input, int channel, short *output) {
    short *history;
    short *cosTable;
    int pos;
    synth->pos[channel] = (synth->pos[channel] - 0x40) & 0x3ff;
    pos = synth->pos[channel];
    history = &synth->buf[channel][pos];
    cosTable = synth->mCosTable;
    if (((unsigned) input & 0x1f) != 0 || ((unsigned) cosTable & 0x1f) != 0) {
        for (;;) {
        }
    }
    CriMpSynTransform(input, cosTable, history);
    pos = synth->pos[channel];
    gCriMpSynWindowFuncs[pos >> 6](&synth->buf[channel][pos], synth->mWindow, output);
}

void CriMpSynSetCosTableSrc(char *table) {
    gCriMpSynCosTableSrc = table;
}
void CriMpSynSetWindowSrc(char *table) {
    gCriMpSynWindowSrc = table;
}

void CriMpSynAddRef(void) {
    if (gCriMpSynTables.count == 0) {
        CriMpSynCopyTables();
    }
    gCriMpSynTables.count++;
}

void CriMpSynCopyTables(void) {
    int i;
    const char *src;
    char *dst;
    if (gCriMpSynTables.ready != 0) {
        return;
    }
    src = gCriMpSynWindowSrc;
    dst = (char *) (((unsigned) src + 0x1f) & ~0x1f);
    gCriMpSynTables.mWindowCopy = dst;
    for (i = 0x400; i >= 0; i--) {
        dst[i] = src[i];
    }
    src = gCriMpSynCosTableSrc;
    dst = (char *) (((unsigned) src + 0x1f) & ~0x1f);
    gCriMpSynTables.mCosTableCopy = dst;
    for (i = 0x1000; i >= 0; i--) {
        dst[i] = src[i];
    }
    gCriMpSynTables.ready = 1;
}

void CriMpSynReleaseRef(void) {
    gCriMpSynTables.count--;
}

MpSyn *CriMpSynCreate(void *work, int size) {
    MpSyn *synth = work;
    memset(synth, 0, size);
    synth->pos[0] = synth->pos[1] = 0x40;
    synth->mWindow = (short *) gCriMpSynTables.mWindowCopy;
    synth->mCosTable = (short *) gCriMpSynTables.mCosTableCopy;
    synth->used = 1;
    return synth;
}

void CriMpSynDestroy(MpSyn *synth) {
    memset(synth, 0, 0x814);
}

void CriAhxSetAllocTable(QEnt (*table)[16], int size) {
    CriSndSetAllocTable(table);
}

extern void CriMpSynWindow0(short *, short *, short *);
extern void CriMpSynWindow1(short *, short *, short *);
extern void CriMpSynWindow2(short *, short *, short *);
extern void CriMpSynWindow3(short *, short *, short *);
extern void CriMpSynWindow4(short *, short *, short *);
extern void CriMpSynWindow5(short *, short *, short *);
extern void CriMpSynWindow6(short *, short *, short *);
extern void CriMpSynWindow7(short *, short *, short *);
extern void CriMpSynWindow8(short *, short *, short *);
extern void CriMpSynWindow9(short *, short *, short *);
extern void CriMpSynWindow10(short *, short *, short *);
extern void CriMpSynWindow11(short *, short *, short *);
extern void CriMpSynWindow12(short *, short *, short *);
extern void CriMpSynWindow13(short *, short *, short *);
extern void CriMpSynWindow14(short *, short *, short *);
extern void CriMpSynWindow15(short *, short *, short *);

void (*gCriMpSynWindowFuncs[16])(short *, short *, short *) = {
    CriMpSynWindow0,  CriMpSynWindow1,  CriMpSynWindow2,  CriMpSynWindow3,  CriMpSynWindow4,  CriMpSynWindow5,
    CriMpSynWindow6,  CriMpSynWindow7,  CriMpSynWindow8,  CriMpSynWindow9,  CriMpSynWindow10, CriMpSynWindow11,
    CriMpSynWindow12, CriMpSynWindow13, CriMpSynWindow14, CriMpSynWindow15,
};

char *gCriMpSynCosTableSrc;
char *gCriMpSynWindowSrc;
MpTab gCriMpSynTables;
