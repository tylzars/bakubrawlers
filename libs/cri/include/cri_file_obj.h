#ifndef CRI_FILE_OBJ_H
#define CRI_FILE_OBJ_H

typedef struct FObj {
    signed char used, state, b2, b3;
    int h4[18];            /* embedded file handle, 0x4..0x4b */
    int *hp;               /* 0x4c */
    int mode;              /* 0x50 */
    int i54;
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
} FObj;

FObj *FObjAlloc(int name, int unused, int flag);
void FObjDealloc(FObj *o);
int FObjSetPos(FObj *o, int off, int whence);
int FObjGetPos(FObj *o);
int FObjStartRead(FObj *o, int n, int arg);
void FObjStopRead(FObj *o);
int FObjGetState(FObj *o);
int FObjGetBlockSize(FObj *o);
void FObjSetBlockSize(FObj *o, int sz);
int FObjGetLastReadSize(FObj *o);
int func_02048264(int a);
int func_0204826c(FObj *o);
void func_020482e0(void);
void func_020482ec(void);
void func_020482f8(void (*fn)(int, char *), int arg);

#endif
