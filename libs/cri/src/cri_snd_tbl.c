/* CRI audio: table setters, reference count and key generator */
#include "cri_snd_tbl.h"
#include "cri_mpa_synth.h"
#include "cri_types.h"

extern QEnt (*gCriSndAllocTable)[16];
SndGlob gCriSndGlob;
extern const s16 gCriPrimeTable[];
extern signed char gCriSndDefaultKeyString[];

signed char gCriSndDefaultKeyString[] = "CRI-MW";
QEnt (*gCriSndAllocTable)[16];

void CriSndSetAllocTableInner(QEnt (*table)[16]) {
    gCriSndAllocTable = table;
}

int CriSndGetAllocTable(int unused, QEnt (**out)[16]) {
    *out = gCriSndAllocTable;
    return 30;
}

int CriSndKeyInit(void) {
    gCriSndGlob.mKeyInitCount++;
    return 0;
}

int CriSndKeyGenerate(signed char *text, int len, s16 *key1, s16 *key2, s16 *key3) {
    s16 value2;
    s16 value1;
    s16 value3;
    int i;
    if (gCriSndGlob.mKeyInitCount == 0) {
        CriSndKeyInit();
    }
    *key1 = 0;
    *key2 = 0;
    *key3 = 0;
    if (text == 0 && len <= 0) {
        return 0;
    }
    value1 = gCriPrimeTable[256];
    for (i = 0; i < len; i++) {
        value1 = gCriPrimeTable[(value1 * gCriPrimeTable[128 + text[i]]) % 1024];
    }
    value2 = gCriPrimeTable[512];
    for (i = 0; i < len; i++) {
        value2 = gCriPrimeTable[(value2 * gCriPrimeTable[128 + text[i]]) % 1024];
    }
    value3 = gCriPrimeTable[768];
    for (i = 0; i < len; i++) {
        value3 = gCriPrimeTable[(value3 * gCriPrimeTable[128 + text[i]]) % 1024];
    }
    *key1 = value1;
    *key2 = value2;
    *key3 = value3;
    return 0;
}

int CriSndKeyGenerateDefault(s16 *key1, s16 *key2, s16 *key3) {
    if (gCriSndGlob.mKeyInitCount == 0) {
        CriSndKeyInit();
    }
    CriSndKeyGenerate(gCriSndDefaultKeyString, 6, key1, key2, key3);
    return 0;
}

void CriSndSetAllocTable(QEnt (*table)[16]) {
    CriSndSetAllocTableInner(table);
}

void CriSndSetScaleTable(int *table, int size) {
    gCriSndGlob.mScaleTable = table;
}

void CriSndSetCosTable(char *table, int size) {
    CriMpSynSetCosTableSrc(table);
}

void CriSndSetWindowTable(char *table, int size) {
    CriMpSynSetWindowSrc(table);
}

void CriSndAddRef(void) {
    if (gCriSndGlob.mRefCount == 0) {
        CriMpSynAddRef();
    }
    gCriSndGlob.mRefCount++;
}

void CriSndReleaseRef(void) {
    if (--gCriSndGlob.mRefCount == 0) {
        CriMpSynReleaseRef();
    }
}
