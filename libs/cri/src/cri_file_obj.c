/* CRI file reader objects */
#include "cri_file_obj.h"
#include "cri_file.h"
#include "cri_fs.h"
#include "cri_err.h"


extern BOOL FS_OpenFile(FSFile *f, const char *path);
extern void FS_CancelFile(FSFile *f);
extern void memset(void *, int, int);

/* Takes a free entry. When FObjParseNitroPath knows the name it gives the handle, base and size; otherwise the file is
   opened by its path on the embedded handle. secsize starts at 0x800. */
FObj *FObjAlloc(char *name, int unused, int flag) {
    char buf[0x200];
    FSFile *parsedFile;
    int parsedBase, parsedSize;
    FObj *file;
    int i, size, unusedSize;
    if (name == 0) {
        FObjCallCallback(0, "E0092908:fname is null.(nitroCiOpen)");
        return 0;
    }
    if (flag != 0) {
        FObjCallCallback(0, "E0092909:rw is illigal.(nitroCiOpen)");
        return 0;
    }
    for (i = 0; i < 10; i++) {
        file = &gCriFiles.ent[i];
        if (file->used == 0) {
            break;
        }
    }
    if (i == 10) {
        FObjCallCallback(0, "E0092910:not enough handle resource.(nitroCiOpen)");
        return 0;
    }
    file->idx = i;
    FObjBuildPath(buf, name);
    if (FObjParseNitroPath(name, &parsedFile, &parsedBase, &parsedSize) == 1) {
        file->mFilePtr = parsedFile;
        file->base = parsedBase;
        size = parsedSize;
    } else {
        FS_InitFile(&file->mFile);
        file->mFilePtr = &file->mFile;
        if (FS_OpenFile(&file->mFile, buf) == 0) {
            FObjCallCallback(0, "E0092920:can't open (nitroCiOpen)");
            return 0;
        }
        file->base = 0;
        size = file->mFilePtr->prop.file.bottom - file->mFilePtr->prop.file.top;
    }
    file->size = size;
    file->secsize = 0x800;
    file->nsect = file->size / file->secsize + (file->size % file->secsize > 0);
    file->pos = 0;
    file->mReadBuf = 0;
    file->mReadSectors = 0;
    file->mLastReadSize = 0;
    file->state = 0;
    file->used = 1;
    file->mode = 0;
    return file;
}

/* Closes the file when it was opened here (mFilePtr == mFile), then clears the entry. */
void FObjDealloc(FObj *file) {
    if (file == 0) {
        return;
    }
    if (file->mFilePtr == &file->mFile) {
        FS_CloseFile(file->mFilePtr);
    }
    file->used = 0;
    memset(file, 0, 0x84);
}

/* pos is in blocks of secsize bytes, clamped to 0..nsect; also seeks the handle to pos * secsize + base. */
int FObjSetPos(FObj *file, int off, int whence) {
    int pos = 0;
    if (file == 0) {
        FObjCallCallback(pos, "E0092912:handl is null.");
        return pos;
    }
    CriLockEnter1();
    if (whence == 0) {
        pos = off;
    } else if (whence == 2) {
        pos = file->nsect + off;
    } else if (whence == 1) {
        pos = file->pos + off;
    }
    if (pos >= file->nsect) {
        pos = file->nsect;
    }
    if (pos <= 0) {
        pos = 0;
    }
    file->pos = pos;
    CriLockLeave1();
    FS_SeekFile(file->mFilePtr, file->pos * file->secsize + file->base, 0);
    return file->pos;
}

int FObjGetPos(FObj *file) {
    if (file != 0) {
        return file->pos;
    }
    FObjCallCallback(0, "E0092912:handl is null.");
    return 0;
}

/* Only queues the read (mode 1, state 2) and returns n; returns 0 while mode is 2; n == 0 completes at once. */
int FObjStartRead(FObj *file, int count, void *buf) {
    if (file == 0) {
        FObjCallCallback(0, "E0092912:handl is null.");
        return 0;
    }
    if (count < 0) {
        FObjCallCallback((int) file, "E0092913:nsct < 0.(nitroCiReqRd)");
        return 0;
    }
    if (buf == 0) {
        FObjCallCallback((int) file, "E0092914:buf is null.(nitroCiReqRd)");
        return 0;
    }
    if (count >= 0x100000) {
        FObjCallCallback((int) file, "E0092915:nsct >= 0x100000 .(nitroCiReqRd)");
        return 0;
    }
    if (file->mode == 2) {
        return 0;
    }
    if (count == 0) {
        file->state = 1;
        return 0;
    }
    CriLockEnter1();
    file->mReadSectors = count;
    file->mReadBytes = file->mReadSectors * file->secsize;
    file->mode = 1;
    file->mReadBuf = buf;
    file->state = 2;
    CriLockLeave1();
    return file->mReadSectors;
}

/* Also clears a finished state 1; the file is cancelled only while a read is pending (state 2). */
void FObjStopRead(FObj *file) {
    int state;
    if (file == 0) {
        FObjCallCallback(0, "E0092912:handl is null.");
        return;
    }
    state = file->state;
    CriLockEnter1();
    file->state = 0;
    file->mode = 0;
    CriLockLeave1();
    if (state == 2) {
        FS_CancelFile(file->mFilePtr);
    }
}

int FObjGetState(FObj *file) {
    if (file != 0) {
        return file->state;
    }
    FObjCallCallback(0, "E0092912:handl is null.");
    return 0;
}

int FObjGetBlockSize(FObj *file) {
    if (file != 0) {
        return file->secsize;
    }
    FObjCallCallback(0, "E0040301:handl is null.");
    return 0;
}

void FObjSetBlockSize(FObj *file, int blockSize) {
    int bytePos;
    if (file == 0) {
        FObjCallCallback(0, "E0040302:handl is null.");
        return;
    }
    if (blockSize % 32 != 0) {
        FObjCallCallback(0, "E0040303:invalidate size.");
        return;
    }
    bytePos = file->pos * file->secsize;
    file->secsize = blockSize;
    file->nsect = file->size / file->secsize + (file->size % file->secsize > 0);
    file->pos = bytePos / file->secsize;
    file->mLastReadSize = file->mReadSectors * file->secsize;
}

/* FObjSetBlockSize also recomputes mLastReadSize from mReadSectors. */
int FObjGetLastReadSize(FObj *file) {
    if (file != 0) {
        return file->mLastReadSize;
    }
    FObjCallCallback(0, "E0092912:handl is null.");
    return 0;
}

int FObjNopControl(void *file) {
    return 0;
}
int FObjGetLastReadSizeUnchecked(FObj *file) {
    return file->mLastReadSize;
}

int FObjGetFileSizeInner(char *name) {
    FSFile *parsedFile;
    int parsedBase, parsedSize;
    FSFile file;
    int len;
    if (FObjParseNitroPath(name, &parsedFile, &parsedBase, &parsedSize) == 1) {
        len = parsedSize;
    } else {
        FS_InitFile(&file);
        if (FS_OpenFile(&file, name) == 0) {
            return 0;
        }
        len = file.prop.file.bottom - file.prop.file.top;
        FS_CloseFile(&file);
    }
    return len;
}

void ChLockEnter(void) {
    CriLockEnter1();
}
void ChLockLeave(void) {
    CriLockLeave1();
}
void ChSetMsgCallback(void (*fn)(int, char *), int arg) {
    CriMsgSetCallback(fn, arg);
}
