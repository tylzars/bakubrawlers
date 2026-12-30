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
typedef struct CriUsrA {
    int p0;
    int p4;
    int p8;
    int pc;
    int p10;
} CriUsrA;
typedef struct CriUsrB {
    int p0[3];
    int flag;
    int p10[4];
    int mode;
} CriUsrB;
typedef struct FObjVt {
    void (*unk00)(void);
    void (*unk04)(void (*)(void *, const char *, int), void *);
    int (*unk08)(char *);
    void *unk0c;
    FObj *(*unk10)(char *, int, int);
    void (*unk14)(FObj *);
    int (*unk18)(FObj *, int, int);
    int (*unk1c)(FObj *);
    int (*unk20)(FObj *, int, void *);
    void *unk24;
    void (*unk28)(FObj *);
    int (*unk2c)(FObj *);
    int (*unk30)(FObj *);
    void (*unk34)(FObj *, int);
    int (*unk38)(FObj *);
    void *unk3c[9];
    int (*unk60)(void *, int);
    void *unk64;
} FObjVt;

extern CriUsrA data_02217a5c;
extern CriUsrB data_02217a9c;
CriFiles data_02217d14;
extern OSThread data_02217ac0;

extern char data_020add20[];
const char *const data_0209e38c = data_020add20;
const char data_0209e390[] = "\nNITROCI/NITRO Ver.1.04 Build:Apr 28 2008 14:12:41\n\0Append: MW4020\n";

extern char *func_02015a6c(char *, const char *);
extern char *strcat(char *, const char *);
extern int FS_ReadFileAsync(FSFile *f, void *buf, int len);
extern int func_02047cf8(FObj *);
extern int memcmp(const void *, const char *, int);
extern int sscanf(const char *, const char *, ...);

void func_02047bf8(void);
void FObjSetCallback(void (*cb)(void *, const char *, int), void *arg);
int func_02047c44(char *path);
int func_02047c94(void *a, int code);
FObjVt data_020add9c = {
    func_02047bf8,    FObjSetCallback,  func_02047c44,       0,   FObjAlloc,     FObjDealloc,
    FObjSetPos,       FObjGetPos,       FObjStartRead,       0,   FObjStopRead,  FObjGetState,
    FObjGetBlockSize, FObjSetBlockSize, FObjGetLastReadSize, {0}, func_02047c94, 0,
};
extern void *data_020ade04;
int CriGetThread0Done(void) {
    return data_02217a9c.flag;
}
void CriSetThread0Done(void) {
    data_02217a9c.flag = 1;
}
void CriClearThread0Done(void) {
    data_02217a9c.flag = 0;
}

int func_02047810(int unused) {
    if (func_02047798() == 0) {
        return 0;
    }
    if ((unsigned) data_02217a9c.mode <= 1) {
        return 0;
    }
    if (CriGetThread0Done() != 0) {
        return 0;
    }
    if (data_02217a5c.p10 == 0) {
        data_02217a5c.p10 = 1;
        func_020478a8();
    }
    func_0204e8ac();
    OS_WakeupThreadDirect(&data_02217ac0);
    return 0;
}

void func_02047884(void) {
    if (data_02217a5c.p0 == 0) {
        return;
    }
    ((void (*)(int)) data_02217a5c.p0)(data_02217a5c.p4);
}

void func_020478a8(void) {
    if (data_02217a5c.p8 == 0) {
        return;
    }
    ((void (*)(int)) data_02217a5c.p8)(data_02217a5c.pc);
}

void func_020478cc(void) {
    func_02048304();
}
void func_020478d8(void) {
    func_02048398();
}
void func_020478e4(void (*fn)(int, char *), int arg) {
    func_020482f8(fn, arg);
}
Ch *func_020478f0(CriVObj **srcs, int n, char *a2) {
    return ChAlloc(srcs, n, a2);
}

void func_020478fc(Ch *a) {
    func_02048718(a);
    ChDealloc(a);
}

void func_02047914(Ch *c, int m) {
    func_0204871c(c, m);
}
void func_02047920(Ch *c, int v) {
    ChSetSndOutStarted(c, v);
}
int func_0204792c(Ch *c) {
    return ChGetFilledSamples(c);
}
int func_02047938(Ch *c) {
    return ChGetSpaceSamples(c);
}
int func_02047944(Ch *c) {
    return func_02048930(c);
}
void func_02047950(void) {
    ChAdvanceAll();
}
void func_0204795c(Ch *c, int v) {
    func_02048f2c(c, v);
}
void func_02047968(Ch *c, int rate) {
    func_02048f38(c, rate);
}
void func_02047974(Ch *c, int v) {
    ChSetVolume(c, v);
}
void func_02047980(Ch *c, int idx, int v) {
    func_02049088(c, idx, v);
}
void func_0204798c(Ch *c, int v) {
    func_02049118(c, v);
}
void func_02047998(Ch *c) {
    func_02049124(c);
}
int func_020479a4(Ch *c) {
    return func_02049138(c);
}
void func_020479b0(Ch *c, int v) {
    func_02049150(c, v);
}

void func_020479bc(Ch *c, int v) {}
int func_020479c0(Ch *c, void *v) {
    return 0;
}

void FObjCallCallback(int code, const char *msg) {
    if (data_02217d14.cb == 0) {
        return;
    }
    data_02217d14.cb(data_02217d14.cbarg, msg, code);
}

const char *func_020479f0(void) {
    return (const char *) &data_020add9c;
}

void func_020479fc(void) {
    data_020ade04 = (void *) data_0209e390;
    __clear(&data_02217d14, 0x738);
}

#pragma explicit_zero_data on
void *data_020ade04 = 0;
#pragma explicit_zero_data reset

void FObjBuildPath(char *dst, char *src) {
    if (src == 0) {
        func_02015a6c(dst, data_02217d14.drive);
    } else if (src[0] == 0) {
        func_02015a6c(dst, data_02217d14.drive);
    } else if (src[0] == 0x5c) {
        dst[0] = data_02217d14.drive[0];
        dst[1] = data_02217d14.drive[1];
        dst[2] = 0;
    } else if (src[1] == 0x3a) {
        dst[0] = 0;
    } else {
        func_02015a6c(dst, data_02217d14.drive);
    }
    if (src == 0) {
        return;
    }
    strcat(dst, src);
}

int func_02047ae8(FObj *o) {
    int r = 0;
    if (data_02217d14.f734 == 0) {
        if (data_02217d14.f730 != 0) {
            r = FS_ReadFile(o->hp, o->i54, o->i74);
        } else {
            r = FS_ReadFileAsync(o->hp, o->i54, o->i74);
        }
        if (o->i74 < 0 || r < 0) {
            r = 0;
        } else {
            o->i74 = r;
            o->mode = 2;
        }
    }
    return (r + o->secsize - 1) / o->secsize;
}

static inline int criIsFlag(FSFile *h) {
    int r;
    if (h->stat & 1) {
        r = 1;
    } else {
        r = 0;
    }
    return r;
}

void func_02047b60(FObj *o) {
    int t = criIsFlag(o->hp);
    if (t != 0) {
        return;
    }
    CriLockEnter1();
    o->mode = 0;
    o->state = 1;
    o->pos = o->pos + o->i74 / o->secsize;
    o->i68 = o->i74;
    o->i6c = 0;
    CriLockLeave1();
}

void func_02047bc8(FObj *o) {
    if (o->mode == 1) {
        func_02047ae8(o);
    }
    if (o->mode != 2) {
        return;
    }
    func_02047b60(o);
}

void func_02047bf8(void) {
    int i;
    FObj *f = data_02217d14.ent;
    for (i = 0; i < 10; i++, f++) {
        if (f->used == 1) {
            func_02047bc8(f);
        }
    }
}

void FObjSetCallback(void (*cb)(void *, const char *, int), void *arg) {
    data_02217d14.cb = cb;
    data_02217d14.cbarg = arg;
}

int func_02047c44(char *path) {
    char buf[0x200];
    int r;
    if (path == 0) {
        FObjCallCallback(0, "E0092901:fname is null.(nitroCiGetFileSize)");
        return 0;
    }
    FObjBuildPath(buf, path);
    r = func_02048274(buf);
    if (r < 0) {
        return 0x7ffff800;
    }
    return r;
}

int func_02047c94(void *a, int code) {
    switch (code) {
        case 0x12c:
            return func_02047cf8(a);
        case 0xc8:
            return func_02048264(a);
        case 0xc9:
            return func_0204826c(a);
        case 0x190:
            return 1;
    }
    return -1;
}

int func_02047cf8(FObj *o) {
    return o->size;
}

int func_02047d00(char *path, FSFile **a, int *b, int *c) {
    if (memcmp("NitroFs", path, 7) == 0) {
        if (sscanf(path, "NitroFs%08x.%08x.%08x", a, b, c) == 3) {
            if (*c == 0) {
                *c = 0x7fffffff;
            }
            return 1;
        }
    }
    *a = 0;
    *b = 0;
    *c = 0;
    return 0;
}
