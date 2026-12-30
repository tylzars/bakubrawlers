/* CRI file reader objects */
#include "cri_file_obj.h"
#include "cri_file.h"
#include "cri_fs.h"
#include "cri_err.h"


extern BOOL FS_OpenFile(FSFile *f, const char *path);
extern void FS_CancelFile(FSFile *f);
extern void memset(void *, int, int);

/* Takes a free entry. When func_02047d00 knows the name it gives the handle, base and size; otherwise the file is
   opened by its path on the embedded handle. secsize starts at 0x800. */
FObj *FObjAlloc(char *name, int unused, int flag) {
    char buf[0x200];
    FSFile *a;
    int b, c;
    FObj *o;
    int i, size, ss;
    if (name == 0) {
        FObjCallCallback(0, "E0092908:fname is null.(nitroCiOpen)");
        return 0;
    }
    if (flag != 0) {
        FObjCallCallback(0, "E0092909:rw is illigal.(nitroCiOpen)");
        return 0;
    }
    for (i = 0; i < 10; i++) {
        o = &data_02217d14.ent[i];
        if (o->used == 0) {
            break;
        }
    }
    if (i == 10) {
        FObjCallCallback(0, "E0092910:not enough handle resource.(nitroCiOpen)");
        return 0;
    }
    o->idx = i;
    FObjBuildPath(buf, name);
    if (func_02047d00(name, &a, &b, &c) == 1) {
        o->hp = a;
        o->base = b;
        size = c;
    } else {
        FS_InitFile(&o->h4);
        o->hp = &o->h4;
        if (FS_OpenFile(&o->h4, buf) == 0) {
            FObjCallCallback(0, "E0092920:can't open (nitroCiOpen)");
            return 0;
        }
        o->base = 0;
        size = o->hp->f28 - o->hp->f24;
    }
    o->size = size;
    o->secsize = 0x800;
    o->nsect = o->size / o->secsize + (o->size % o->secsize > 0);
    o->pos = 0;
    o->i54 = 0;
    o->i6c = 0;
    o->i68 = 0;
    o->state = 0;
    o->used = 1;
    o->mode = 0;
    return o;
}

/* Closes the file when it was opened here (hp == h4), then clears the entry. */
void FObjDealloc(FObj *o) {
    if (o == 0) {
        return;
    }
    if (o->hp == &o->h4) {
        FS_CloseFile(o->hp);
    }
    o->used = 0;
    memset(o, 0, 0x84);
}

/* pos is in blocks of secsize bytes, clamped to 0..nsect; also seeks the handle to pos * secsize + base. */
int FObjSetPos(FObj *o, int off, int whence) {
    int r = 0;
    if (o == 0) {
        FObjCallCallback(r, "E0092912:handl is null.");
        return r;
    }
    CriLockEnter1();
    if (whence == 0) {
        r = off;
    } else if (whence == 2) {
        r = o->nsect + off;
    } else if (whence == 1) {
        r = o->pos + off;
    }
    if (r >= o->nsect) {
        r = o->nsect;
    }
    if (r <= 0) {
        r = 0;
    }
    o->pos = r;
    CriLockLeave1();
    FS_SeekFile(o->hp, o->pos * o->secsize + o->base, 0);
    return o->pos;
}

int FObjGetPos(FObj *o) {
    if (o != 0) {
        return o->pos;
    }
    FObjCallCallback(0, "E0092912:handl is null.");
    return 0;
}

/* Only queues the read (mode 1, state 2) and returns n; returns 0 while mode is 2; n == 0 completes at once. */
int FObjStartRead(FObj *o, int n, void *buf) {
    if (o == 0) {
        FObjCallCallback(0, "E0092912:handl is null.");
        return 0;
    }
    if (n < 0) {
        FObjCallCallback((int) o, "E0092913:nsct < 0.(nitroCiReqRd)");
        return 0;
    }
    if (buf == 0) {
        FObjCallCallback((int) o, "E0092914:buf is null.(nitroCiReqRd)");
        return 0;
    }
    if (n >= 0x100000) {
        FObjCallCallback((int) o, "E0092915:nsct >= 0x100000 .(nitroCiReqRd)");
        return 0;
    }
    if (o->mode == 2) {
        return 0;
    }
    if (n == 0) {
        o->state = 1;
        return 0;
    }
    CriLockEnter1();
    o->i6c = n;
    o->i74 = o->i6c * o->secsize;
    o->mode = 1;
    o->i54 = buf;
    o->state = 2;
    CriLockLeave1();
    return o->i6c;
}

/* Also clears a finished state 1; the file is cancelled only while a read is pending (state 2). */
void FObjStopRead(FObj *o) {
    int st;
    if (o == 0) {
        FObjCallCallback(0, "E0092912:handl is null.");
        return;
    }
    st = o->state;
    CriLockEnter1();
    o->state = 0;
    o->mode = 0;
    CriLockLeave1();
    if (st == 2) {
        FS_CancelFile(o->hp);
    }
}

int FObjGetState(FObj *o) {
    if (o != 0) {
        return o->state;
    }
    FObjCallCallback(0, "E0092912:handl is null.");
    return 0;
}

int FObjGetBlockSize(FObj *o) {
    if (o != 0) {
        return o->secsize;
    }
    FObjCallCallback(0, "E0040301:handl is null.");
    return 0;
}

void FObjSetBlockSize(FObj *o, int sz) {
    int pos;
    if (o == 0) {
        FObjCallCallback(0, "E0040302:handl is null.");
        return;
    }
    if (sz % 32 != 0) {
        FObjCallCallback(0, "E0040303:invalidate size.");
        return;
    }
    pos = o->pos * o->secsize;
    o->secsize = sz;
    o->nsect = o->size / o->secsize + (o->size % o->secsize > 0);
    o->pos = pos / o->secsize;
    o->i68 = o->i6c * o->secsize;
}

/* i68; FObjSetBlockSize also recomputes it from i6c. */
int FObjGetLastReadSize(FObj *o) {
    if (o != 0) {
        return o->i68;
    }
    FObjCallCallback(0, "E0092912:handl is null.");
    return 0;
}

int func_02048264(void *a) {
    return 0;
}
int func_0204826c(FObj *o) {
    return o->i68;
}

int func_02048274(char *name) {
    FSFile *a;
    int b, c;
    FSFile tmp;
    int len;
    if (func_02047d00(name, &a, &b, &c) == 1) {
        len = c;
    } else {
        FS_InitFile(&tmp);
        if (FS_OpenFile(&tmp, name) == 0) {
            return 0;
        }
        len = tmp.f28 - tmp.f24;
        FS_CloseFile(&tmp);
    }
    return len;
}

void func_020482e0(void) {
    CriLockEnter1();
}
void func_020482ec(void) {
    CriLockLeave1();
}
void func_020482f8(void (*fn)(int, char *), int arg) {
    CriMsgSetCallback(fn, arg);
}
