#ifndef CRI_FILE_OBJ_H
#define CRI_FILE_OBJ_H

#include <nitro/private/fs_dev.h>

typedef struct FObj {
    signed char used, state, b2, b3;
    FSFile h4;             /* embedded file handle, 0x4..0x4b */
    FSFile *hp;            /* 0x4c */
    int mode;              /* 0x50 */
    void *i54;             /* 0x54, the read buffer */
    int secsize;           /* 0x58 */
    int size;              /* 0x5c */
    int nsect;             /* 0x60 */
    int pos;               /* 0x64 */
    int i68;
    int i6c;
    int i70;
    int i74;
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
    int f730, f734;
} CriFiles;

extern CriFiles data_02217d14;

FObj *FObjAlloc(char *name, int unused, int flag);
void FObjDealloc(FObj *o);
int FObjSetPos(FObj *o, int off, int whence);
int FObjGetPos(FObj *o);
int FObjStartRead(FObj *o, int n, void *buf);
void FObjStopRead(FObj *o);
int FObjGetState(FObj *o);
int FObjGetBlockSize(FObj *o);
void FObjSetBlockSize(FObj *o, int sz);
int FObjGetLastReadSize(FObj *o);
int func_02048264(void *a);
int func_02048274(char *name);
int func_0204826c(FObj *o);
void func_020482e0(void);
void func_020482ec(void);
void func_020482f8(void (*fn)(int, char *), int arg);

#endif
