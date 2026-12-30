// The byte source the Mobiclip player reads a movie from: a file of the card.
#include "Video/MobiclipPlayer.hpp"

struct FSFile {
    u8 pad[0x24];
    u32 mTop, mBottom, mPos; // 24, 28, 2c
};

extern "C" {
int FS_WaitAsync(FSFile *);
int FS_SeekFile(FSFile *, u32, u32);
int FS_ReadFile(FSFile *, void *, u32);
int FS_ReadFileAsync(FSFile *, void *, u32);

int ReaderInit(Reader *r, FSFile *file) {
    r->mFile = file;
    r->mSize = file->mBottom - file->mTop;
    r->mPos = r->mFile->mPos - r->mFile->mTop;
    r->mAsyncReadPending = 0;
    return 1;
}
}

int Reader::Seek(void *addr) {
    u32 pos = (u32) addr;
    if (mAsyncReadPending == 1) {
        FS_WaitAsync(mFile);
        mAsyncReadPending = 0;
    }
    if (FS_SeekFile(mFile, pos, 0) == 0) {
        return 0;
    }
    mPos = pos;
    return 1;
}

int Reader::Read(void *dst, u32 size) {
    if (mAsyncReadPending == 1) {
        FS_WaitAsync(mFile);
        FS_SeekFile(mFile, mPos, 0);
        mAsyncReadPending = 0;
    }
    if (FS_ReadFile(mFile, dst, size) == -1) {
        return 0;
    }
    mPos += size;
    return 1;
}

// Returns the offset of the wanted bytes inside dst (0 when the read does not start).
int Reader::StartAlignedRead(void *dst, u32 size) {
    u32 aligned = mPos & -0x200;
    u32 off = mPos - aligned;
    u32 len = size + off;
    if (len & 0x1ff) {
        len = (len & -0x200) + 0x200;
    }
    FS_SeekFile(mFile, aligned, 0);
    if (FS_ReadFileAsync(mFile, dst, len) == -1) {
        return 0;
    }
    mPos += size;
    mAsyncReadPending = 1;
    return off;
}

void Reader::Wait() {
    if (mAsyncReadPending == 1) {
        FS_WaitAsync(mFile);
    }
    mAsyncReadPending = 0;
}

void Reader::Close() {
    Wait();
}
