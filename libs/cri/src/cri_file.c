/* CRI middleware: ADX flag setter, error callback, name table, file stream objects, 8-slot pool
 */
#include "cri_state.h"
#include "cri_file.h"
#include "cri_misc_tail.h"
#include "cri_snd_out.h"
#include "cri_adx_buf.h"
#include "cri_err.h"
#include "cri_wave_ch.h"
#pragma dont_inline on

extern CriFilVt gCriFilVt;
extern void *memset(void *, int, int);
extern void strncpy(char *, const char *, int);
extern int strncmp(const char *, const char *, int);
extern unsigned strlen(const char *);
extern unsigned strtoul(char *, char **, int);
extern void CopyBytes(void *, int, int);

SndOut gSndOuts[8];
void (*gCriSndOutShortCallback)(SndOut *, void *);
CriFil gCriFils[10];
CriErrCb gCriFilErrCallback;
CriNameEnt *gCriNameTable;
int gCriNameTableCount;
struct {
    char text[0x100];
} gCriMsgText;
CriMsgCb gCriMsgCallback;
const char *volatile const gCriFilVersion = "\nMFCI/NITRO Ver.1.22 Build:Apr 28 2008 14:12:45\n";

extern void CriFilCallErrorCallback(int, void *);
extern unsigned CriParseHexPair(char *, unsigned *);
extern int CriParseHexPairSecond(char *);
extern CriFil *CriFilFindFree(void);
extern void CriFilClear(CriFil *);
extern void CriFilInit(CriFil *);
extern void CriFilResetState(CriFil *);
extern int CriFilGetLastReadSize(CriFil *);
extern void SndOutSetResample(SndOut *, short);
extern void SndOutSetAllStrmFrames(short);
extern unsigned CriStrToUnsigned(char *, char **, int);
extern unsigned CriParseUnsigned(char *, char **, int);
extern void CriFilNopAdvance(CriFil *);
extern CriNameEnt *CriNameTableFind(char *);
extern void CriFilLockEnter(void);
extern void CriFilLockLeave(void);

void ChSetPause(Ch *rna, int paused) {
    int state;
    if (rna == 0) {
        return;
    }
    state = rna->mState;
    if (paused == ((rna->flags & 8) == 8 ? 1 : 0)) {
        return;
    }
    CriAdxLockEnter();
    rna->flags = (rna->flags & ~8) | (paused << 3);
    CriAdxLockLeave();
    if (state != 2) {
        return;
    }
    if (paused == 1) {
        ChSetSndOutStarted(rna, 0);
    } else {
        ChSetSndOutStarted(rna, 1);
    }
}

void AdxSetSpreadMono(AdxOutputView *adx, int spreadMono) {
    adx->mOutput->mSpreadMono = spreadMono;
}

void CriMsgInit(void) {
    memset(gCriMsgText.text, 0, 0x100);
    gCriMsgCallback.fn = 0;
    gCriMsgCallback.arg = 0;
}

void CriMsgExit(void) {
    memset(gCriMsgText.text, 0, 0x100);
    gCriMsgCallback.fn = 0;
    gCriMsgCallback.arg = 0;
}

void CriMsgSetCallback(void (*fn)(int, char *), int arg) {
    gCriMsgCallback.fn = fn;
    gCriMsgCallback.arg = arg;
}

void CriMsgSendText(char *msg) {
    strncpy(gCriMsgText.text, msg, 0xff);
    if (gCriMsgCallback.fn) {
        gCriMsgCallback.fn(gCriMsgCallback.arg, gCriMsgText.text);
    }
}

/* Never runs in this build: CriNameTableGetValue, its only caller, returns -1 first. */
CriNameEnt *CriNameTableFind(char *name) {
    int i;
    CriNameEnt *entry;
    int count;
    if (name[0] == 0) {
        return 0;
    }
    entry = gCriNameTable;
    count = gCriNameTableCount;
    for (i = 0; i < count; i++) {
        if (strncmp((char *) entry, name, 12) == 0) {
            return entry;
        }
        entry++;
    }
    return 0;
}

/* Always -1 in this build: nothing writes gCriNameTable. */
int CriNameTableGetValue(char *name, int *out) {
    CriNameEnt *entry;
    if (gCriNameTable == 0) {
        return -1;
    }
    entry = CriNameTableFind(name);
    if (entry == 0) {
        return -3;
    }
    *out = entry->val;
    return 0;
}

void CriFilLockEnter(void) {
    CriLockEnter1();
}

void CriFilLockLeave(void) {
    CriLockLeave1();
}

char *CriFilGetDevice(void) {
    int version = (int) gCriFilVersion;
    return (char *) &gCriFilVt;
}

void CriFilCallErrorCallback(int file, void *msg) {
    if (gCriFilErrCallback.fn) {
        gCriFilErrCallback.fn(gCriFilErrCallback.arg, (int) msg, file);
    }
}

unsigned CriStrToUnsigned(char *str, char **end, int base) {
    return strtoul(str, end, base);
}

unsigned CriParseUnsigned(char *str, char **end, int base) {
    unsigned value = 0;
    int chr;
    for (;;) {
        chr = *str;
        if (chr >= '0' && chr <= '9') {
            chr -= '0';
        } else if (chr >= 'a' && chr <= 'f') {
            chr -= 'a' - 10;
        } else if (chr >= 'A' && chr <= 'F') {
            chr -= 'A' - 10;
        } else {
            break;
        }
        value = base * value + chr;
        str++;
    }
    *end = str;
    return value;
}

unsigned CriParseHexPair(char *str, unsigned *out) {
    char *ptr;
    unsigned first;
    if (strlen(str) >= 0x12) {
        CriFilCallErrorCallback(0, 0);
    }
    ptr = str;
    first = CriParseUnsigned(str, &ptr, 16);
    if (*ptr != 0) {
        ptr++;
    }
    if (out != 0) {
        *out = CriStrToUnsigned(ptr, &ptr, 16);
    }
    return first;
}

void CriFilNopAdvance(CriFil *file) {}

void CriFilAdvanceAll(void) {
    int i;
    for (i = 0; i < 10; i++) {
        if (gCriFils[i].used != 0) {
            CriFilNopAdvance(&gCriFils[i]);
        }
    }
}

void CriFilSetErrorCallback(void (*fn)(int, int, int), int arg) {
    gCriFilErrCallback.fn = fn;
    gCriFilErrCallback.arg = arg;
}

int CriParseHexPairSecond(char *str) {
    unsigned second;
    CriParseHexPair(str, &second);
    return second;
}

CriFil *CriFilFindFree(void) {
    CriFil *file = 0;
    int i;
    for (i = 0; i < 10; i++) {
        if (gCriFils[i].used == 0) {
            file = &gCriFils[i];
            break;
        }
    }
    return file;
}

void CriFilClear(CriFil *file) {
    memset(file, 0, 0x38);
}

void CriFilInit(CriFil *file) {
    file->ssize = 0x800;
    file->mSize = CriParseHexPairSecond(file->name);
    file->nsec = (file->mSize + (file->ssize - 1)) / file->ssize;
    file->pos = 0;
    file->cnt = 0;
    file->mLastReadSize = 0;
    file->state = 0;
    file->used = 1;
}

void CriFilAdvanceAll(void);
void CriFilSetErrorCallback(void (*fn)(int, int, int), int arg);
CriFil *CriFilAlloc(char *name, int unused, int readWrite);
void CriFilDealloc(CriFil *file);
int CriFilSetPos(CriFil *file, int off, int whence);
int CriFilGetPos(CriFil *file);
int CriFilRead(CriFil *file, int count, char *buf);
int CriFilGetState(CriFil *file);
int CriFilGetBlockSize(CriFil *file);
void CriFilSetBlockSize(CriFil *file, int blockSize);
int CriFilControl(CriFil *file, int code);
CriFilVt gCriFilVt = {
    CriFilAdvanceAll,
    CriFilSetErrorCallback,
    CriParseHexPairSecond,
    0,
    CriFilAlloc,
    CriFilDealloc,
    CriFilSetPos,
    CriFilGetPos,
    CriFilRead,
    0,
    CriFilResetState,
    CriFilGetState,
    CriFilGetBlockSize,
    CriFilSetBlockSize,
    CriFilGetLastReadSize,
    {0},
    CriFilControl,
    0,
};

CriFil *CriFilAlloc(char *name, int unused, int readWrite) {
    CriFil *file;
    if (name == 0) {
        CriFilCallErrorCallback(0, "E01100301:fname is null.(mfCiOpen)");
        return 0;
    }
    if (readWrite != 0) {
        CriFilCallErrorCallback(0, "E01100302:rw is illigal.(mfCiOpen)");
        return 0;
    }
    file = CriFilFindFree();
    if (file == 0) {
        CriFilCallErrorCallback(0, "E01100303:not enough handle resource.(mfCiOpen)");
        return 0;
    }
    CriCopyString(file->name, 0x12, name);
    CriFilInit(file);
    return file;
}

void CriFilDealloc(CriFil *file) {
    if (file == 0) {
        return;
    }
    CriFilResetState(file);
    if (file->used == 1) {
        file->used = 0;
        CriFilClear(file);
    }
}

int CriFilSetPos(CriFil *file, int off, int whence) {
    int pos;
    int count;
    if (file == 0) {
        CriFilCallErrorCallback(0, "E01100305:handl is null.");
        return 0;
    }
    CriFilLockEnter();
    if (whence == 0) {
        file->pos = off;
    } else if (whence == 2) {
        file->pos = file->nsec + off;
    } else if (whence == 1) {
        file->pos = file->pos + off;
    }
    count = file->nsec;
    pos = file->pos;
    if (pos >= count) {
        pos = count;
    }
    file->pos = pos;
    if (pos <= 0) {
        pos = 0;
    }
    file->pos = pos;
    CriFilLockLeave();
    return file->pos;
}

int CriFilGetPos(CriFil *file) {
    if (file != 0) {
        return file->pos;
    }
    CriFilCallErrorCallback(0, "E01100306:handl is null.");
    return 0;
}

int CriFilRead(CriFil *file, int count, char *buf) {
    int offset;
    int bytes;
    int rem;
    unsigned size;
    unsigned base;
    if (file == 0) {
        CriFilCallErrorCallback(0, "E01100307:handl is null.");
        return 0;
    }
    if (count < 0) {
        CriFilCallErrorCallback((int) file, "E01100308:nsct < 0.(mfCiReqRd)");
        return 0;
    }
    if (buf == 0) {
        CriFilCallErrorCallback((int) file, "E01100309:buf is null.(mfCiReqRd)");
        return 0;
    }
    if (count == 0) {
        file->state = 1;
        return 0;
    }
    if (file->state == 2) {
        return 0;
    }
    CriFilLockEnter();
    file->mLastReadSize = 0;
    rem = file->nsec - file->pos;
    if (count >= rem) {
        count = rem;
    }
    file->cnt = count;
    offset = file->pos * file->ssize;
    bytes = file->cnt * file->ssize;
    if (bytes == 0) {
        file->state = 1;
        CriFilLockLeave();
        return 0;
    }
    file->off = offset;
    file->len = bytes;
    file->state = 2;
    base = CriParseHexPair(file->name, &size);
    rem = size - file->off;
    if (file->len <= rem) {
        rem = file->len;
    }
    CriFilLockLeave();
    CopyBytes(buf, base + file->off, file->len);
    memset(buf + rem, 0, file->len - rem);
    CriFilLockEnter();
    file->mLastReadSize = file->cnt * file->ssize;
    file->pos = file->pos + file->cnt;
    file->state = 1;
    CriFilLockLeave();
    return file->cnt;
}

void CriFilResetState(CriFil *file) {
    if (file == 0) {
        CriFilCallErrorCallback(0, "E0092912:handl is null.");
        return;
    }
    CriFilLockEnter();
    file->state = 0;
    CriFilLockLeave();
}

int CriFilGetState(CriFil *file) {
    if (file != 0) {
        return file->state;
    }
    CriFilCallErrorCallback(0, "E0092912:handl is null.");
    return 0;
}

int CriFilGetBlockSize(CriFil *file) {
    if (file != 0) {
        return file->ssize;
    }
    CriFilCallErrorCallback(0, "E0040301:handl is null.");
    return 0;
}

void CriFilSetBlockSize(CriFil *file, int blockSize) {
    int bytePos;
    if (file == 0) {
        CriFilCallErrorCallback(0, "E0040302:handl is null.");
        return;
    }
    bytePos = file->pos * file->ssize;
    file->ssize = blockSize;
    file->nsec = (file->mSize + (file->ssize - 1)) / file->ssize;
    file->pos = bytePos / file->ssize;
    file->mLastReadSize = file->cnt * blockSize;
}

int CriFilGetLastReadSize(CriFil *file) {
    if (file != 0) {
        return file->mLastReadSize;
    }
    CriFilCallErrorCallback(0, "E0092912:handl is null.");
    return 0;
}

int CriFilControl(CriFil *file, int code) {
    if (file == 0) {
        return 0;
    }
    switch (code) {
        case 300:
            return file->mSize;
        case 301:
            return 0;
        case 302:
            return file->mSize;
        case 200:
            return 0;
        case 201:
            return CriFilGetLastReadSize(file);
        case 202:
            return 0;
        case 203:
            return CriParseHexPairSecond((char *) file);
        case 204:
            return 0;
        case 205:
            return CriParseHexPairSecond((char *) file);
        case 299:
            return 0;
        case 600:
            return 1;
        case 400:
            return 0;
    }
    return -1;
}

void SndOutInitAll(void) {
    __clear(gSndOuts, sizeof(gSndOuts));
    gCriSndOutShortCallback = 0;
    SndOutSetResample(0, 1);
    SndOutSetAllStrmFrames(2);
}

void SndOutNopExitAll(void) {}

void SndOutSetAllStrmFrames(short frames) {
    int i;
    for (i = 0; i < 8; i++) {
        gSndOuts[i].mStrmFrames = frames;
    }
}

void SndOutSetResample(SndOut *out, short resample) {
    int i;
    if (out == 0) {
        for (i = 0; i < 8; i++) {
            gSndOuts[i].resample = resample;
            gSndOuts[i].mode = 8;
        }
    } else {
        out->resample = resample;
        out->mode = 8;
    }
}

int SndOutGetResample(SndOut *out) {
    return out->resample;
}

SndOut *SndOutAlloc(int index, char *buffers, unsigned char channelNo, ...) {
    int i;
    int offset;
    unsigned char *buf;
    for (i = 0; i < 8; i++) {
        if (gSndOuts[i].flags == 0) {
            break;
        }
    }
    if (i == 8) {
        return 0;
    }
    offset = i * 0x90;
    InitSndStrm(&gSndOuts[i].strm);
    if (ReserveSndStrmChannels(&gSndOuts[i].strm, 1, &channelNo) == 0) {
        return 0;
    }
    buf = (unsigned char *) (index * 0x1800 + buffers);
    gSndOuts[i].buf = buf;
    gSndOuts[i].mTimerPeriod = 16;
    gSndOuts[i].size = 0x1800;
    gSndOuts[i].flags = 1;
    gSndOuts[i].id = channelNo;
    return &gSndOuts[i];
}

void SndOutDealloc(SndOut *out) {
    if (out == 0 || out->flags == 0) {
        return;
    }
    SndOutStop(out);
    NNS_SndStrmFreeChannel(&out->strm);
    out->cb = 0;
    out->flags = 0;
}
