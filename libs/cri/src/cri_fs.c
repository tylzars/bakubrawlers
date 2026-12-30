/* CRI middleware */
#include "cri_file_obj.h"
#include "cri_fs.h"
#include "cri_adx_api.h"
#include "cri_state.h"
#include "cri_err.h"
#include "cri_file.h"
#include "cri_thread.h"
#include "cri_wave_ch.h"
#include <nitro/private/os_types.h>
typedef struct CriIdleHooks {
    int mStartHook;
    int mStartArg;
    int mEndHook;
    int mEndArg;
    int mEnded;
} CriIdleHooks;
typedef struct CriThreadCtlView {
    int p0[3];
    int mVBlankDone;
    int p10[4];
    int mode;
} CriThreadCtlView;
typedef struct FObjVt {
    void (*mAdvance)(void);
    void (*mSetCallback)(void (*)(void *, const char *, int), void *);
    int (*mGetSizeByPath)(char *);
    void *unk0c;
    FObj *(*mOpen)(char *, int, int);
    void (*mClose)(FObj *);
    int (*mSetPos)(FObj *, int, int);
    int (*mGetPos)(FObj *);
    int (*mRead)(FObj *, int, void *);
    void *unk24;
    void (*mStopRead)(FObj *);
    int (*mGetState)(FObj *);
    int (*mGetBlockSize)(FObj *);
    void (*mSetBlockSize)(FObj *, int);
    int (*mGetLastReadSize)(FObj *);
    void *unk3c[9];
    int (*mControl)(void *, int);
    void *unk64;
} FObjVt;

extern CriIdleHooks gCriIdleHooks;
extern CriThreadCtlView gCriThreadCtl;
CriFiles gCriFiles;
extern OSThread gCriVBlankThread;

extern char gCriThreadVersion[];
const char *const gCriThreadVersionPtr = gCriThreadVersion;
const char gFObjVersion[] = "\nNITROCI/NITRO Ver.1.04 Build:Apr 28 2008 14:12:41\n\0Append: MW4020\n";

extern char *strcpy(char *, const char *);
extern char *strcat(char *, const char *);
extern int FS_ReadFileAsync(FSFile *f, void *buf, int len);
extern int FObjGetSize(FObj *);
extern int memcmp(const void *, const char *, int);
extern int sscanf(const char *, const char *, ...);

void FObjAdvanceAll(void);
void FObjSetCallback(void (*cb)(void *, const char *, int), void *arg);
int FObjGetFileSize(char *path);
int FObjControl(void *file, int code);
FObjVt gFObjVt = {
    FObjAdvanceAll,   FObjSetCallback,  FObjGetFileSize,     0,   FObjAlloc,    FObjDealloc,
    FObjSetPos,       FObjGetPos,       FObjStartRead,       0,   FObjStopRead, FObjGetState,
    FObjGetBlockSize, FObjSetBlockSize, FObjGetLastReadSize, {0}, FObjControl,  0,
};
extern void *gFObjVersionPtr;
int CriGetVBlankThreadDone(void) {
    return gCriThreadCtl.mVBlankDone;
}
void CriSetVBlankThreadDone(void) {
    gCriThreadCtl.mVBlankDone = 1;
}
void CriClearVBlankThreadDone(void) {
    gCriThreadCtl.mVBlankDone = 0;
}

int CriThreadExecVBlank(int unused) {
    if (CriThreadGetRefCount() == 0) {
        return 0;
    }
    if ((unsigned) gCriThreadCtl.mode <= 1) {
        return 0;
    }
    if (CriGetVBlankThreadDone() != 0) {
        return 0;
    }
    if (gCriIdleHooks.mEnded == 0) {
        gCriIdleHooks.mEnded = 1;
        CriCallIdleEndHook();
    }
    CriExecVBlank();
    OS_WakeupThreadDirect(&gCriVBlankThread);
    return 0;
}

void CriCallIdleStartHook(void) {
    if (gCriIdleHooks.mStartHook == 0) {
        return;
    }
    ((void (*)(int)) gCriIdleHooks.mStartHook)(gCriIdleHooks.mStartArg);
}

void CriCallIdleEndHook(void) {
    if (gCriIdleHooks.mEndHook == 0) {
        return;
    }
    ((void (*)(int)) gCriIdleHooks.mEndHook)(gCriIdleHooks.mEndArg);
}

void RnaAddRef(void) {
    func_02048304();
}
void RnaReleaseRef(void) {
    func_02048398();
}
void RnaSetMsgCallback(void (*fn)(int, char *), int arg) {
    ChSetMsgCallback(fn, arg);
}
Ch *RnaAlloc(CriVObj **srcs, int count, char *buf) {
    return ChAlloc(srcs, count, buf);
}

void RnaDealloc(Ch *rna) {
    func_02048718(rna);
    ChDealloc(rna);
}

void RnaSetTransfer(Ch *rna, int enabled) {
    func_0204871c(rna, enabled);
}
void RnaSetSndOutStarted(Ch *rna, int started) {
    ChSetSndOutStarted(rna, started);
}
int RnaGetFilledSamples(Ch *rna) {
    return ChGetFilledSamples(rna);
}
int RnaGetSpaceSamples(Ch *rna) {
    return ChGetSpaceSamples(rna);
}
int RnaGetState(Ch *rna) {
    return func_02048930(rna);
}
void RnaAdvanceAll(void) {
    ChAdvanceAll();
}
void RnaSetNumChannels(Ch *rna, int numChannels) {
    func_02048f2c(rna, numChannels);
}
void RnaSetSampleRate(Ch *rna, int rate) {
    func_02048f38(rna, rate);
}
void RnaSetVolume(Ch *rna, int volume) {
    ChSetVolume(rna, volume);
}
void RnaSetPan(Ch *rna, int idx, int pan) {
    func_02049088(rna, idx, pan);
}
void RnaSetOutputBits(Ch *rna, int outputBits) {
    func_02049118(rna, outputBits);
}
void RnaSetEndOfData(Ch *rna) {
    func_02049124(rna);
}
int RnaGetStatePause(Ch *rna) {
    return func_02049138(rna);
}
void RnaSetPause(Ch *rna, int paused) {
    ChSetPause(rna, paused);
}

void RnaNopSetTotalSamples(Ch *rna, int totalSamples) {}
int RnaNopSetHeader(Ch *rna, void *header) {
    return 0;
}

void FObjCallCallback(int code, const char *msg) {
    if (gCriFiles.cb == 0) {
        return;
    }
    gCriFiles.cb(gCriFiles.cbarg, msg, code);
}

const char *FObjGetDevice(void) {
    return (const char *) &gFObjVt;
}

void FObjInitAll(void) {
    gFObjVersionPtr = (void *) gFObjVersion;
    __clear(&gCriFiles, 0x738);
}

#pragma explicit_zero_data on
void *gFObjVersionPtr = 0;
#pragma explicit_zero_data reset

void FObjBuildPath(char *dst, char *src) {
    if (src == 0) {
        strcpy(dst, gCriFiles.drive);
    } else if (src[0] == 0) {
        strcpy(dst, gCriFiles.drive);
    } else if (src[0] == 0x5c) {
        dst[0] = gCriFiles.drive[0];
        dst[1] = gCriFiles.drive[1];
        dst[2] = 0;
    } else if (src[1] == 0x3a) {
        dst[0] = 0;
    } else {
        strcpy(dst, gCriFiles.drive);
    }
    if (src == 0) {
        return;
    }
    strcat(dst, src);
}

int FObjIssueRead(FObj *file) {
    int result = 0;
    if (gCriFiles.mReadSuspended == 0) {
        if (gCriFiles.mUseSyncRead != 0) {
            result = FS_ReadFile(file->mFilePtr, file->mReadBuf, file->mReadBytes);
        } else {
            result = FS_ReadFileAsync(file->mFilePtr, file->mReadBuf, file->mReadBytes);
        }
        if (file->mReadBytes < 0 || result < 0) {
            result = 0;
        } else {
            file->mReadBytes = result;
            file->mode = 2;
        }
    }
    return (result + file->secsize - 1) / file->secsize;
}

static inline int criIsFlag(FSFile *file) {
    int busy;
    if (file->stat & 1) {
        busy = 1;
    } else {
        busy = 0;
    }
    return busy;
}

void FObjFinishRead(FObj *file) {
    int busy = criIsFlag(file->mFilePtr);
    if (busy != 0) {
        return;
    }
    CriLockEnter1();
    file->mode = 0;
    file->state = 1;
    file->pos = file->pos + file->mReadBytes / file->secsize;
    file->mLastReadSize = file->mReadBytes;
    file->mReadSectors = 0;
    CriLockLeave1();
}

void FObjAdvance(FObj *file) {
    if (file->mode == 1) {
        FObjIssueRead(file);
    }
    if (file->mode != 2) {
        return;
    }
    FObjFinishRead(file);
}

void FObjAdvanceAll(void) {
    int i;
    FObj *file = gCriFiles.ent;
    for (i = 0; i < 10; i++, file++) {
        if (file->used == 1) {
            FObjAdvance(file);
        }
    }
}

void FObjSetCallback(void (*cb)(void *, const char *, int), void *arg) {
    gCriFiles.cb = cb;
    gCriFiles.cbarg = arg;
}

int FObjGetFileSize(char *path) {
    char buf[0x200];
    int size;
    if (path == 0) {
        FObjCallCallback(0, "E0092901:fname is null.(nitroCiGetFileSize)");
        return 0;
    }
    FObjBuildPath(buf, path);
    size = FObjGetFileSizeInner(buf);
    if (size < 0) {
        return 0x7ffff800;
    }
    return size;
}

int FObjControl(void *file, int code) {
    switch (code) {
        case 0x12c:
            return FObjGetSize(file);
        case 0xc8:
            return FObjNopControl(file);
        case 0xc9:
            return FObjGetLastReadSizeUnchecked(file);
        case 0x190:
            return 1;
    }
    return -1;
}

int FObjGetSize(FObj *file) {
    return file->size;
}

int FObjParseNitroPath(char *path, FSFile **file, int *base, int *size) {
    if (memcmp("NitroFs", path, 7) == 0) {
        if (sscanf(path, "NitroFs%08x.%08x.%08x", file, base, size) == 3) {
            if (*size == 0) {
                *size = 0x7fffffff;
            }
            return 1;
        }
    }
    *file = 0;
    *base = 0;
    *size = 0;
    return 0;
}
