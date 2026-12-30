#include "System/FileSystem.hpp"
#include "System/GameSystem.hpp"
#include "Unknown/UnkFunctions.hpp"

#include <nitro/mi.h>
#include <nitro/os.h>
#include <nitro/private/fs_dev.h>

struct UncompContextLZ {
    u32 mWords[5];
};

// The asynchronous load in progress
struct AsyncLoadState {
    /* 00 */ u32 mHeader; // compression header
    /* 04 */ UncompContextLZ mContext;
    /* 18 */ u32 *mOutSize;
    /* 1c */ u32 mSize;
    /* 20 */ u32 mRequestedSize;
    /* 24 */ u32 mChunk;
    /* 28 */ u32 mRemaining;
    /* 2c */ void *mBuffer;
    /* 30 */ void *mTemp;
    /* 34 */ u8 mOwnsBuffer;
    /* 35 */ u8 mMode;
    /* 36 */ u8 mActive;
};


u32 gLoadHeader; // compression header read by the blocking loader
UncompContextLZ gLoadFileUncompContext;
AsyncLoadState gAsyncLoad;
extern FSFile gFsFile; // FileSystemData.cpp
static inline BOOL IsBusy(const FSFile *file) {
    if (file->stat & 1) {
        return TRUE;
    }
    return FALSE;
}

extern "C" int FS_SeekFile(void *file, s32 offset, u32 origin);
extern "C" int FS_ReadFile(void *file, void *dst, u32 len);
extern "C" int FS_ReadFileAsync(void *file, void *dst, u32 len);
extern "C" int FS_CloseFile(void *file);
extern "C" void FS_WaitFile(void *file);
extern "C" void FS_CancelFile(void *file);
extern "C" int FS_OpenFile(void *file, const char *path);
extern "C" void FS_InitFile(void *file);
extern "C" void MI_InitUncompContextLZ(void *ctx, void *dst, const void *header);
extern "C" int MI_UncompLZChunk(void *ctx, void *src, u32 len);
extern "C" void DC_FlushRange(void *buf, u32 size);

static inline void NextChunk() {
    if (gAsyncLoad.mRemaining > 0x2000) {
        gAsyncLoad.mChunk = 0x2000;
    } else {
        gAsyncLoad.mChunk = gAsyncLoad.mRemaining;
    }
}

static inline void ReadChunk() {
    gAsyncLoad.mRemaining -= gAsyncLoad.mChunk;
    FS_ReadFileAsync(&gFsFile, gAsyncLoad.mTemp, gAsyncLoad.mChunk);
}

BOOL OpenFileWithLanguageSuffix(const char *path);

void InitFileSystem() {
    sprintf(gCurrentDir, "/");
    FS_InitFile(&gFsFile);
    MI_CpuFill8(&gAsyncLoad, 0, sizeof(gAsyncLoad));
}

void *LoadFile(const char *path, u32 unk2, u32 unk3, u32 unk4, u32 *outSize, u32 unk6) {
    void *buffer = (void *) unk2;
    u32 offset = unk3;
    u32 size = unk4;
    u32 mode = unk6;
    void *p;
    if (mode == 0) {
        mode = (offset | size) != 0 ? 1 : 2;
    }
    if (mode == 1) {
        OpenFileWithLanguageSuffix(path);
        if (size == 0) {
            size = gFsFile.f28 - gFsFile.f24 - offset;
        }
        if (outSize) {
            *outSize = size;
        }
        p = buffer;
        if (buffer == NULL) {
            p = OS_AllocFromHeap(OS_ARENA_MAIN, OS_CURRENT_HEAP_HANDLE, size);
        }
        FS_SeekFile(&gFsFile, offset, 0);
        if (FS_ReadFile(&gFsFile, p, size) < 0) {
            if (buffer == NULL) {
                OS_FreeToHeap(OS_ARENA_MAIN, OS_CURRENT_HEAP_HANDLE, p);
                p = NULL;
            }
            if (outSize) {
                *outSize = 0;
            }
        }
        FS_CloseFile(&gFsFile);
        buffer = p;
    } else {
        OpenFileWithLanguageSuffix(path);
        if (size == 0) {
            size = gFsFile.f28 - gFsFile.f24 - offset;
        }
        FS_SeekFile(&gFsFile, offset, 0);
        FS_ReadFile(&gFsFile, &gLoadHeader, 4);
        u32 unpacked = gLoadHeader >> 8;
        if (buffer == NULL) {
            buffer = OS_AllocFromHeap(OS_ARENA_MAIN, OS_CURRENT_HEAP_HANDLE, unpacked);
        }
        p = OS_AllocFromHeap(OS_ARENA_MAIN, OS_CURRENT_HEAP_HANDLE, 0x2000);
        MI_InitUncompContextLZ(&gLoadFileUncompContext, buffer, &gLoadHeader);
        u32 chunk;
        do {
            chunk = size > 0x2000 ? 0x2000 : size;
            FS_ReadFile(&gFsFile, p, chunk);
            size -= chunk;
        } while (MI_UncompLZChunk(&gLoadFileUncompContext, p, chunk) != 0);
        FS_CloseFile(&gFsFile);
        OS_FreeToHeap(OS_ARENA_MAIN, OS_CURRENT_HEAP_HANDLE, p);
        size = unpacked;
        if (outSize) {
            *outSize = size;
        }
    }
    if (buffer) {
        DC_FlushRange(buffer, size);
    }
    return buffer;
}

void *LoadFileAsync(const char *path, u32 unk2, u32 unk3, u32 unk4, u32 *outSize, u32 unk6) {
    void *buffer = (void *) unk2;
    u32 offset = unk3;
    u32 size = unk4;
    u32 compressed;
    u32 mode = unk6;
    switch (mode) {
        case 2:
            compressed = 1;
            break;
        case 1:
            compressed = 0;
            break;
        case 0:
            if ((offset | size) != 0) {
                compressed = 0;
            } else {
                compressed = 1;
            }
            break;
    }
    gAsyncLoad.mRequestedSize = size;
    if (compressed == 0) {
        OpenFileWithLanguageSuffix(path);
        if (size == 0) {
            size = gFsFile.f28 - gFsFile.f24 - offset;
        }
        if (outSize) {
            *outSize = size;
        }
        if (buffer == NULL) {
            buffer = OS_AllocFromHeap(OS_ARENA_MAIN, OS_CURRENT_HEAP_HANDLE, size);
            gAsyncLoad.mOwnsBuffer = 1;
        } else {
            gAsyncLoad.mOwnsBuffer = 0;
        }
        FS_SeekFile(&gFsFile, offset, 0);
        FS_ReadFileAsync(&gFsFile, buffer, size);
    } else {
        OpenFileWithLanguageSuffix(path);
        if (size == 0) {
            size = gFsFile.f28 - gFsFile.f24 - offset;
        }
        FS_SeekFile(&gFsFile, offset, 0);
        FS_ReadFileAsync(&gFsFile, &gAsyncLoad.mHeader, 4);
        gAsyncLoad.mOwnsBuffer = 0;
    }
    gAsyncLoad.mMode = compressed;
    gAsyncLoad.mBuffer = buffer;
    gAsyncLoad.mOutSize = outSize;
    gAsyncLoad.mSize = size;
    gAsyncLoad.mActive = 1;
    gAsyncLoad.mTemp = NULL;
    return buffer;
}

void *GetAsyncLoadBuffer() {
    return gAsyncLoad.mBuffer;
}

u8 IsAsyncLoadActive() {
    return gAsyncLoad.mActive;
}

void UpdateAsyncLoad() {
    if (!gAsyncLoad.mActive) {
        return;
    }
    if (IsBusy(&gFsFile)) {
        return;
    }
    if (gAsyncLoad.mMode == 0) {
        FS_CloseFile(&gFsFile);
        gAsyncLoad.mActive = 0;
        DC_FlushRange(gAsyncLoad.mBuffer, gAsyncLoad.mSize);
        return;
    }
    if (gAsyncLoad.mMode == 1) {
        u32 unpacked = gAsyncLoad.mHeader >> 8;
        if (gAsyncLoad.mBuffer == NULL) {
            gAsyncLoad.mBuffer = OS_AllocFromHeap(OS_ARENA_MAIN, OS_CURRENT_HEAP_HANDLE, unpacked);
            gAsyncLoad.mOwnsBuffer = 1;
        }
        gAsyncLoad.mTemp = OS_AllocFromHeap(OS_ARENA_MAIN, OS_CURRENT_HEAP_HANDLE, 0x2000);
        MI_InitUncompContextLZ(&gAsyncLoad.mContext, gAsyncLoad.mBuffer, &gAsyncLoad.mHeader);
        gAsyncLoad.mRemaining = gAsyncLoad.mSize;
        if (gAsyncLoad.mRequestedSize == 0) {
            gAsyncLoad.mSize = unpacked;
        } else {
            gAsyncLoad.mSize = gAsyncLoad.mRequestedSize;
        }
        if (gAsyncLoad.mOutSize) {
            *gAsyncLoad.mOutSize = gAsyncLoad.mSize;
        }
        NextChunk();
        ReadChunk();
        gAsyncLoad.mMode = 2;
        return;
    }
    if (MI_UncompLZChunk(&gAsyncLoad.mContext, gAsyncLoad.mTemp, gAsyncLoad.mChunk) != 0) {
        NextChunk();
        ReadChunk();
        return;
    }
    FS_CloseFile(&gFsFile);
    gAsyncLoad.mActive = 0;
    OS_FreeToHeap(OS_ARENA_MAIN, OS_CURRENT_HEAP_HANDLE, gAsyncLoad.mTemp);
    DC_FlushRange(gAsyncLoad.mBuffer, gAsyncLoad.mSize);
}

void StopAsyncLoad() {
    if (!gAsyncLoad.mActive) {
        return;
    }
    FS_CancelFile(&gFsFile);
    FS_WaitFile(&gFsFile);
    FS_CloseFile(&gFsFile);
    if (gAsyncLoad.mOwnsBuffer) {
        OS_FreeToHeap(OS_ARENA_MAIN, OS_CURRENT_HEAP_HANDLE, gAsyncLoad.mBuffer);
    }
    if (gAsyncLoad.mTemp) {
        OS_FreeToHeap(OS_ARENA_MAIN, OS_CURRENT_HEAP_HANDLE, gAsyncLoad.mTemp);
    }
    gAsyncLoad.mActive = 0;
}

// Opens gFsFile on "<path>_<GetLanguageSuffix()>"; when the suffix is NULL or that open fails, on <path>.
// TRUE when one opened (the callers ignore it).
BOOL OpenFileWithLanguageSuffix(const char *path) {
    char buf[0x80];
    BOOL ok = FALSE;
    const char *suffix = GameSystem::Get().GetLanguageSuffix();
    if (suffix) {
        sprintf(buf, "%s_%s", path, suffix);
        ok = FS_OpenFile(&gFsFile, buf);
    }
    if (!ok) {
        ok = FS_OpenFile(&gFsFile, path);
    }
    return ok;
}
