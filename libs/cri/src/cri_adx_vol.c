/* Two objects live in this unit.
   CriMemBlk (0xc bytes, as in cri_mem_blk.c): its vtable data_0209e4ac lists
   CriMemBlkAllocAdx..CriMemBlkRequestStartFileRange (cri_mem_blk.c) and func_02050f68..func_020510a4 below;
   func_020510ac sets it up. Those below work on the Adx object at +4 (the AdxAlloc / AdxAllocNch1 result stored by
   CriMemBlkAllocAdx): most hand it and their other arguments, unchanged, to a cri_adx_ctrl.c / cri_adx_obj.c function;
   func_02050fc8 maps AdxGetState's result, func_0205102c raises the value to at least -960 first, func_0205105c /
   func_02051078 act only when their first argument is 0, and func_020510a4 returns the object. CriX (0x60 bytes,
   CriXCreate checks the size): the pool fader object, created by PoolAddRef in a Pool's buf (cri_adx_pool.c);
   func_020511f4 stores the owning Pool at +0. */
typedef struct CriMemBlk {
    void *vt;                         /* 0x00, data_0209e4ac */
    void *adx;                        /* 0x04 */
    int src;                          /* 0x08 */
} CriMemBlk;
typedef struct CriMemSrc CriMemSrc;
typedef struct CriMemBlkVt {
    int (*unk00)(CriMemBlk *, CriMemSrc *, int, int);
    void (*unk04)(CriMemBlk *);
    void (*unk08)(CriMemBlk *, int);
    void (*unk0c)(CriMemBlk *, int, int, int);
    void (*unk10)(CriMemBlk *, int, int);
    void (*unk14)(CriMemBlk *, int, int);
    void (*unk18)(CriMemBlk *, int, int);
    void (*unk1c)(CriMemBlk *);
    void (*unk20)(CriMemBlk *, int);
    int (*unk24)(CriMemBlk *);
    int (*unk28)(CriMemBlk *);
    void (*unk2c)(CriMemBlk *, int);
    int (*unk30)(CriMemBlk *);
    void (*unk34)(CriMemBlk *, int, int);
    int (*unk38)(CriMemBlk *, int);
    void (*unk3c)(CriMemBlk *, int);
    void *(*unk40)(CriMemBlk *);
} CriMemBlkVt;
extern const CriMemBlkVt data_0209e4ac;

typedef struct CriX {
    void *pool;                       /* 0x00, the owning Pool: its slot[4] are read in func_020511fc */
    int h;
    char sub[0x44];
    int f4c;
    signed char mode;
    int t54, t58, t5c;
} CriX;

extern char data_020b0120[], data_020b0154[], data_020b0188[], data_020b01b8[], data_020b01f0[];

char data_020b0120[] = "E2003091209 ACSVHL_Create : Work pointor is NULL.";
char data_020b0154[] = "E2003091210 ACSVHL_Create : Work size is too small.";
char data_020b0188[] = "E2003091600 ACSVHL_Init : Already initialized.";
char data_020b01b8[] = "E2003091601 ACSVHL_Init : Failed to initialize ACSFDR.";
char data_020b01f0[] = "RIFF";
extern void func_0204359c(void *, int, int), AdxStartBuf(void *, int, int), AdxStartHdrEntry(void *, int, int);
extern void AdxStop(void *), func_02043478(void *, int);
extern int func_020434ac(void *);
extern int AdxGetState(void *);
extern void func_02043188(void *, int);
extern int func_020431fc(void *);
extern void func_02043378(void *, int);
extern void SendErrWrapper(void *);
extern int PoolObjIsInit(int), func_0204f98c(int), PoolObjGetState(int), func_0204f8ec(int);
extern int CriFaderCreate(void *, int);
extern void func_020506e0(int);
extern int CriFaderGetState(int), CriFaderGetValue(int);
extern void CriFaderStart(int, int, int, int, int);
extern void CriFaderAdvance(int);
extern void memset(void *, int, int);
extern int memcmp(void *, void *, int);
void func_02051414(CriX *o, int m);
int func_0205141c(CriX *o);
int func_02051448(CriX *o);
void CriXReset(CriX *o);

void func_02050f68(CriMemBlk *o, int a, int b) {
    func_0204359c(o->adx, a, b);
}
void func_02050f78(CriMemBlk *o, int a, int b) {
    AdxStartBuf(o->adx, a, b);
}
void func_02050f88(CriMemBlk *o, int a, int b) {
    AdxStartHdrEntry(o->adx, a, b);
}
void func_02050f98(CriMemBlk *o) {
    AdxStop(o->adx);
}
void func_02050fa8(CriMemBlk *o, int v) {
    func_02043478(o->adx, v);
}
int func_02050fb8(CriMemBlk *o) {
    return func_020434ac(o->adx);
}

int func_02050fc8(CriMemBlk *o) {
    switch (AdxGetState(o->adx)) {
        case 0:
            return 0;
        case 1:
        case 2:
            return 1;
        case 3:
        case 4:
            return 2;
        case 5:
            return 3;
        case 6:
            return 4;
        default:
            return 4;
    }
}

void func_0205102c(CriMemBlk *o, int v) {
    if (v < -960) {
        v = -960;
    }
    func_02043188(o->adx, v);
}

int func_0205104c(CriMemBlk *o) {
    return func_020431fc(o->adx);
}

void func_0205105c(CriMemBlk *o, int a, int v) {
    if (a != 0) {
        return;
    }
    func_02043188(o->adx, v);
}

int func_02051078(CriMemBlk *o, int a) {
    if (a != 0) {
        return 0;
    }
    return func_020431fc(o->adx);
}

void func_02051094(CriMemBlk *o, int v) {
    func_02043378(o->adx, v);
}
void *func_020510a4(CriMemBlk *o) {
    return o->adx;
}

void func_020510ac(CriMemBlk *o) {
    o->vt = (void *) &data_0209e4ac;
    o->adx = 0;
    o->src = 0;
}

CriX *CriXCreate(CriX *o, unsigned size) {
    if (o == 0) {
        SendErrWrapper(data_020b0120);
        return 0;
    }
    if (size < 0x60) {
        SendErrWrapper(data_020b0154);
        return 0;
    }
    CriXReset(o);
    return o;
}

void func_02051110(CriX *o) {
    if (o == 0) {
        return;
    }
    CriXReset(o);
}

int func_02051124(CriX *o) {
    if (o->h != 0) {
        SendErrWrapper(data_020b0188);
        return 0;
    }
    o->h = CriFaderCreate(o->sub, 0x44);
    if (o->h == 0) {
        SendErrWrapper(data_020b01b8);
        return 0;
    }
    CriFaderStart(o->h, 0, 0, 0, 0);
    return 1;
}

void func_020511a4(CriX *o) {
    if (o->h == 0) {
        return;
    }
    func_020506e0(o->h);
    o->h = 0;
}

void func_020511c8(CriX *o) {
    o->f4c = 0;
}
int func_020511d4(CriX *o) {
    return o->f4c;
}
int func_020511dc(CriX *o) {
    return o->mode;
}
int func_020511e4(CriX *o) {
    return CriFaderGetValue(o->h);
}
void func_020511f4(CriX *o, void *pool) {
    o->pool = pool;
}

void func_020511fc(CriX *o) {
    int i;
    int busy = 0;
    for (i = 0; i < 4; i++) {
        int s = ((int *) o->pool)[i];
        if (s != 0 && PoolObjIsInit(s) != 0 && func_0204f98c(s) == 2) {
            switch (PoolObjGetState(s)) {
                case 0:
                case 3:
                case 4:
                    break;
                case 1:
                case 2:
                    if (func_0204f8ec(s) == 0) {
                        busy = 1;
                    }
                    break;
            }
        }
    }
    switch (o->mode) {
        case 0:
            if (busy == 1) {
                CriFaderStart(o->h, -o->t5c, o->t54, 0, 0);
                func_02051414(o, 1);
            }
            break;
        case 1:
            if (busy == 0) {
                CriFaderStart(o->h, 0, func_0205141c(o), 0, 0);
                func_02051414(o, 3);
            } else if (CriFaderGetState(o->h) == 0) {
                func_02051414(o, 2);
            }
            break;
        case 2:
            if (busy == 0) {
                CriFaderStart(o->h, 0, o->t58, 0, 0);
                func_02051414(o, 3);
            }
            break;
        case 3:
            if (busy == 1) {
                CriFaderStart(o->h, -o->t5c, func_02051448(o), 0, 0);
                func_02051414(o, 1);
            } else if (CriFaderGetState(o->h) == 0) {
                func_02051414(o, 0);
            }
            break;
    }
    CriFaderAdvance(o->h);
}

void CriXReset(CriX *o) {
    o->pool = 0;
    o->h = 0;
    memset(o->sub, 0, 0x44);
    o->f4c = 0;
    o->mode = 0;
    o->t54 = 30;
    o->t58 = 60;
    o->t5c = 120;
}

void func_02051414(CriX *o, int m) {
    o->mode = m;
}

int func_0205141c(CriX *o) {
    int a = o->t54;
    unsigned r = CriFaderGetValue(o->h);
    return a - a * (int) r / -o->t5c;
}

int func_02051448(CriX *o) {
    unsigned r = CriFaderGetValue(o->h);
    return o->t54 - o->t58 * (int) r / -o->t5c;
}

/* Against the fixed 4 bytes at data_020b01f0; 0 when found, -1 when not; *out = the byte offset. */
int FindFourBytes(char *s, int n, short *out) {
    int lim = n - 3;
    int found = 0x7fffffff;
    int i = 0;
    if (lim > 0) {
        do {
            if (memcmp(s + i, data_020b01f0, 4) == 0) {
                if (i >= 0x7fffffff) {
                    i = 0x7fffffff;
                }
                found = i;
                break;
            }
            i++;
        } while (i < lim);
    }
    if (found != 0x7fffffff) {
        *out = found;
        return 0;
    }
    *out = 0;
    return -1;
}

void func_020514f8(void) {}
void func_020514fc(void) {}
void func_02051500(void) {}
void func_02051504(void) {}
void func_02051508(void) {}
void func_0205150c(void) {}
void func_02051510(void) {}
int func_02051514(void) {
    return 0;
}
void func_0205151c(void) {}
void func_02051520(void) {}
void func_02051524(void) {}

extern int CriMemBlkAllocAdx(CriMemBlk *m, CriMemSrc *s, int a, int b);
extern void CriMemBlkDeallocAdx(CriMemBlk *m);
extern void CriMemBlkRequestStartFile(CriMemBlk *m, int a);
extern void CriMemBlkRequestStartFileRange(CriMemBlk *m, int a, int b, int c);
const CriMemBlkVt data_0209e4ac = {
    CriMemBlkAllocAdx,
    CriMemBlkDeallocAdx,
    CriMemBlkRequestStartFile,
    CriMemBlkRequestStartFileRange,
    func_02050f68,
    func_02050f78,
    func_02050f88,
    func_02050f98,
    func_02050fa8,
    func_02050fb8,
    func_02050fc8,
    func_0205102c,
    func_0205104c,
    func_0205105c,
    func_02051078,
    func_02051094,
    func_020510a4,
};

#pragma explicit_zero_data on
int *data_020b01f8 = 0;
#pragma explicit_zero_data reset
