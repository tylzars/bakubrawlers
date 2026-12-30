#ifndef CRI_FILE_OBJ_H
#define CRI_FILE_OBJ_H

#include <nitro/private/fs_dev.h>

typedef struct FObj {
    signed char used, state, b2, b3;
    FSFile mFile;             /* embedded file handle, 0x4..0x4b */
    FSFile *mFilePtr;            /* 0x4c */
    int mode;              /* 0x50 */
    void *mReadBuf;             /* 0x54 */
    int secsize;           /* 0x58 */
    int size;              /* 0x5c */
    int nsect;             /* 0x60 */
    int pos;               /* 0x64 */
    int mLastReadSize;
    int mReadSectors;
    int i70;
    int mReadBytes;
    int i78;
    int idx;               /* 0x7c */
    int base;              /* 0x80 */
} FObj;                    /* 0x84 */

/* the file objects and the drive they are opened under */
typedef struct CriFiles {
    FObj ent[10];          /* 0x000 */
    char drive[2];         /* 0x528 */
    char pad[0x1fe];
    void (*cb)(void *, const char *, int);  /* 0x728 */
    void *cbarg;           /* 0x72c */
    int mUseSyncRead, mReadSuspended;
} CriFiles;

extern CriFiles gCriFiles;

FObj *FObjAlloc(char *name, int unused, int flag);
void FObjDealloc(FObj *file);
int FObjSetPos(FObj *file, int off, int whence);
int FObjGetPos(FObj *file);
int FObjStartRead(FObj *file, int count, void *buf);
void FObjStopRead(FObj *file);
int FObjGetState(FObj *file);
int FObjGetBlockSize(FObj *file);
void FObjSetBlockSize(FObj *file, int blockSize);
int FObjGetLastReadSize(FObj *file);
int FObjNopControl(void *file);
int FObjGetFileSizeInner(char *name);
int FObjGetLastReadSizeUnchecked(FObj *file);
void ChLockEnter(void);
void ChLockLeave(void);
void ChSetMsgCallback(void (*fn)(int, char *), int arg);

#endif
