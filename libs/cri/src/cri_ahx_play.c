/* CRI play object, 0x0204d968-0x0204dfcc */
typedef struct CriPair {
    void *p;
    int n;
} CriPair;
struct CriVObj;
typedef struct CriVt {
    int pad[6];
    void (*get)(struct CriVObj *, int, int, CriPair *);      /* 0x18 */
    void (*put)(struct CriVObj *, int, CriPair *);           /* 0x1c */
    void (*commit)(struct CriVObj *, int, CriPair *);        /* 0x20 */
    int (*size)(struct CriVObj *, int);                      /* 0x24 */
} CriVt;
typedef struct CriVObj {
    const CriVt *vt;
} CriVObj;

typedef struct CriPlay {
    void *dec;                 /* 0x00 */
    void *bits;                /* 0x04 */
    signed char used;          /* 0x08 */
    signed char state;         /* 0x09 */
    signed char nch;           /* 0x0a */
    signed char f0b;           /* 0x0b */
    int i0c;
    CriVObj *src;              /* 0x10 */
    CriVObj *ch[2];            /* 0x14 */
    int i1c, i20, i24, i28, i2c;
    int i30, i34, i38, i3c, i40;
    void (*cb44)(int);
    int arg48;
    void (*cb4c)(int, int, int, int);
    int arg50;
} CriPlay;

extern void *memset(void *, int, int);
extern void func_0204ad0c(int, int);
extern void func_0204ad1c(int, int);
extern void func_0204ad28(int, int);
extern void func_0204ad34(void);
extern void func_0204ad64(void);
extern void *SndPlayerCreate(void *, int);
extern void SndPlayerRelease(void *);
extern void SndPlayerReset(void *);
extern void SndPlayerResetAndSetSrc(void *, void *);
extern void SndPlayerReadHdr(void *);
extern int func_0204b150(void *);
extern int func_0204b224(void *);
extern int func_0204b238(void *, int, int, int);
extern int func_0204b2dc(void *);
extern int func_0204b2e8(void *);
extern int func_0204b2f4(void *);
extern int func_0204b314(void *);
extern void func_0204bdd4(int *, int *);
extern void func_020517b4(int *, int *);
extern void func_020517dc(int *, int *);
extern void func_0204d95c(int, int);
extern void *CriBitsCreate(CriVObj *, void *, int);
extern void CriBitsClear(void *);
extern void CriBitsReset(void *, CriVObj *);
extern int CriBitsGetPos(void *);
extern int CriBitsIsEmpty(void *);
extern int data_02218f38;
short data_020af618[0x220] = {
    0,  -1,  13,  -28,  127,  -322, 410,   -2343, 4689, 2343, 410, 322,  127, 28,  13, 1,
    0,  -1,  13,  -32,  125,  -344, 372,   -2458, 4686, 2227, 445, 299,  128, 25,  12, 1,
    0,  -2,  13,  -36,  122,  -367, 330,   -2573, 4678, 2111, 477, 276,  130, 21,  12, 1,
    0,  -2,  14,  -40,  118,  -389, 285,   -2687, 4664, 1996, 505, 253,  130, 18,  12, 1,
    0,  -2,  14,  -44,  113,  -411, 236,   -2801, 4644, 1882, 530, 231,  130, 15,  11, 1,
    0,  -2,  14,  -48,  108,  -433, 183,   -2913, 4619, 1768, 552, 209,  129, 12,  11, 1,
    0,  -3,  14,  -52,  102,  -454, 127,   -3024, 4588, 1655, 571, 187,  128, 9,   11, 1,
    0,  -3,  14,  -57,  95,   -474, 67,    -3133, 4552, 1543, 586, 166,  127, 6,   10, 0,
    0,  -3,  14,  -61,  88,   -494, 4,     -3240, 4510, 1433, 599, 145,  125, 4,   10, 0,
    0,  -3,  13,  -66,  80,   -513, -62,   -3345, 4463, 1324, 609, 125,  122, 2,   9,  0,
    0,  -4,  13,  -71,  70,   -530, -132,  -3448, 4411, 1217, 616, 105,  119, 0,   9,  0,
    0,  -4,  12,  -75,  60,   -547, -206,  -3548, 4354, 1112, 620, 86,   116, -1,  8,  0,
    0,  -4,  12,  -80,  49,   -562, -283,  -3645, 4293, 1009, 622, 68,   113, -3,  8,  0,
    0,  -5,  11,  -84,  37,   -576, -363,  -3739, 4226, 909,  622, 50,   109, -5,  7,  0,
    0,  -5,  11,  -89,  25,   -588, -447,  -3830, 4155, 811,  619, 34,   106, -6,  7,  0,
    0,  -6,  10,  -93,  11,   -599, -533,  -3917, 4080, 715,  614, 17,   102, -7,  6,  0,
    0,  -6,  9,   -97,  -2,   -607, -623,  -4001, 4001, 623,  607, 2,    97,  -9,  6,  0,
    0,  -6,  7,   -102, -17,  -614, -715,  -4080, 3917, 533,  599, -11,  93,  -10, 6,  0,
    0,  -7,  6,   -106, -34,  -619, -811,  -4155, 3830, 447,  588, -25,  89,  -11, 5,  0,
    0,  -7,  5,   -109, -50,  -622, -909,  -4226, 3739, 363,  576, -37,  84,  -11, 5,  0,
    0,  -8,  3,   -113, -68,  -622, -1009, -4293, 3645, 283,  562, -49,  80,  -12, 4,  0,
    0,  -8,  1,   -116, -86,  -620, -1112, -4354, 3548, 206,  547, -60,  75,  -12, 4,  0,
    0,  -9,  0,   -119, -105, -616, -1217, -4411, 3448, 132,  530, -70,  71,  -13, 4,  0,
    0,  -9,  -2,  -122, -125, -609, -1324, -4463, 3345, 62,   513, -80,  66,  -13, 3,  0,
    0,  -10, -4,  -125, -145, -599, -1433, -4510, 3240, -4,   494, -88,  61,  -14, 3,  0,
    0,  -10, -6,  -127, -166, -586, -1543, -4552, 3133, -67,  474, -95,  57,  -14, 3,  0,
    -1, -11, -9,  -128, -187, -571, -1655, -4588, 3024, -127, 454, -102, 52,  -14, 3,  0,
    -1, -11, -12, -129, -209, -552, -1768, -4619, 2913, -183, 433, -108, 48,  -14, 2,  0,
    -1, -11, -15, -130, -231, -530, -1882, -4644, 2801, -236, 411, -113, 44,  -14, 2,  0,
    -1, -12, -18, -130, -253, -505, -1996, -4664, 2687, -285, 389, -118, 40,  -14, 2,  0,
    -1, -12, -21, -130, -276, -477, -2111, -4678, 2573, -330, 367, -122, 36,  -13, 2,  0,
    -1, -12, -25, -128, -299, -445, -2227, -4686, 2458, -372, 344, -125, 32,  -13, 1,  0,
    0,  0,   0,   0,    0,    0,    0,     0,     0,    0,    0,   0,    0,   0,   0,  0,
    0,  0,   0,   0,    0,    0,    0,     0,     0,    0,    0,   0,    0,   0,   0,  0,
};
struct {
    short *table;
    int size;
} data_020af610 = {data_020af618, 0x440};
const char *volatile const data_0209e420 = "\nAHX/NITRO Ver.1.85 Build:Apr 28 2008 14:12:47\n";

extern void func_0204dfcc(int *, int *);
extern void CriPlayReset(CriPlay *);
extern void func_0204df00(CriPair *, int, CriPair *, CriPair *);
extern void CriPlayAdvanceState2(CriPlay *);
extern void CriPlayAdvanceState1(CriPlay *);
extern int func_0204df88(CriPlay *);
extern int func_0204df98(CriPlay *);

int data_02218f38;

void func_0204d968(int a, int b) {
    func_0204ad0c(a, b);
}
void func_0204d974(int a, int b) {
    func_0204ad1c(a, b);
}
void func_0204d980(int a, int b) {
    func_0204ad28(a, b);
}

void func_0204d98c(void) {
    int a, b;
    data_0209e420;
    data_0209e420;
    if (data_02218f38 == 0) {
        func_020517b4(&a, &b);
        func_0204d95c(a, b);
        func_020517dc(&a, &b);
        func_0204d968(a, b);
        func_0204bdd4(&a, &b);
        func_0204d974(a, b);
        func_0204dfcc(&a, &b);
        func_0204d980(a, b);
        func_0204ad34();
    }
    data_02218f38++;
}

void func_0204da34(void) {
    if (data_02218f38 == 1) {
        func_0204ad64();
    }
    data_02218f38--;
}

void CriPlayReset(CriPlay *o) {
    o->i0c = 0;
    o->i1c = 0;
    o->i20 = 0;
    o->i24 = 0;
    o->i28 = 0;
    o->i2c = 0;
    o->i30 = 0x7fffffff;
    o->i34 = -1;
    o->i38 = 0;
    o->i3c = 0;
    o->f0b = 0;
}

CriPlay *CriPlayCreate(CriVObj *h, int n, CriVObj **arr, char *buf, int size) {
    char *end;
    CriPlay *o = (CriPlay *) (((unsigned) buf + 7) & ~7);
    char *p;
    char *q;
    int i;
    end = buf + size;
    memset(o, 0, 0x54);
    p = (char *) ((((unsigned) o + 0x5b)) & ~7);
    q = p + 0x34;
    if (q > end) {
        return 0;
    }
    o->bits = CriBitsCreate(h, p, 0x34);
    if (o->bits == 0) {
        return 0;
    }
    q = (char *) (((unsigned) q + 7) & ~7);
    if (q + 0x250 + 0x1000 > end) {
        CriBitsClear(o->bits);
        return 0;
    }
    o->dec = SndPlayerCreate(q, 0x1250);
    if (o->dec == 0) {
        CriBitsClear(o->bits);
        return 0;
    }
    o->nch = n;
    o->src = h;
    for (i = 0; i < n; i++) {
        o->ch[i] = arr[i];
    }
    o->state = 0;
    CriPlayReset(o);
    o->cb44 = 0;
    o->arg48 = 0;
    o->cb4c = 0;
    o->arg50 = 0;
    o->used = 1;
    return o;
}

void CriPlayRelease(CriPlay *o) {
    if (o == 0) {
        return;
    }
    if (o->bits) {
        void *b = o->bits;
        o->bits = 0;
        CriBitsClear(b);
    }
    if (o->dec) {
        void *d = o->dec;
        o->dec = 0;
        SndPlayerRelease(d);
    }
    memset(o, 0, 0x54);
}

int CriPlayGetState(CriPlay *o) {
    return o->state;
}
void CriPlaySetSrc(CriPlay *o, CriVObj *s) {
    o->src = s;
}

void CriPlayStart(CriPlay *o) {
    CriPlayReset(o);
    CriBitsReset(o->bits, o->src);
    SndPlayerResetAndSetSrc(o->dec, o->bits);
    o->state = 1;
}

/* Also called by cri_mpa_dec.c's func_0204bfb0 on every poll while CriPlayGetState is 0, and once it is 3. */
void CriPlayStop(CriPlay *o) {
    SndPlayerReset(o->dec);
    o->state = 0;
}

void CriPlayAdvanceState1(CriPlay *o) {
    if (o->src->vt->size(o->src, 1) < 0x24) {
        return;
    }
    SndPlayerReadHdr(o->dec);
    func_0204b150(o->dec);
    o->state = 2;
}

void CriPlayAdvanceState2(CriPlay *o) {
    CriPair in;
    CriPair out;
    int c = o->f0b;
    void *dec = o->dec;
    CriVObj *src = o->src;
    int unit, blk, n, take, lim;
    void (*cb)(int, int, void *, int);

    if (c == 1 && src->vt->size(src, 1) == 0 && CriBitsIsEmpty(o->bits) == 1) {
        o->state = 3;
        return;
    }
    blk = func_0204df98(o);
    unit = func_0204df88(o) / 8;
    if ((int) (o->ch[0]->vt->size(o->ch[0], 0) / unit) < blk) {
        return;
    }
    if (func_0204b224(dec) != 0) {
        int r = func_0204b150(dec);
        if (r == 1) {
            o->state = 3;
            return;
        }
        if (r == -1) {
            return;
        }
    }
    o->ch[0]->vt->get(o->ch[0], 0, blk * unit, &in);
    if (blk != (int) (in.n / unit)) {
        o->ch[0]->vt->put(o->ch[0], 0, &in);
        return;
    }
    n = func_0204b238(dec, (int) in.p, 0, blk);
    if (o->i20 < 0x1e0) {
        take = 0;
    } else {
        take = n;
    }
    lim = func_0204b2f4(o->dec);
    if (take + o->i28 > lim) {
        take = lim - o->i28;
    }
    func_0204df00(&in, take * unit, &in, &out);
    cb = (void (*)(int, int, void *, int)) o->cb4c;
    if (cb && take > 0) {
        cb(o->arg50, 0, in.p, in.n);
    }
    o->ch[0]->vt->commit(o->ch[0], 1, &in);
    o->ch[0]->vt->put(o->ch[0], 0, &out);
    o->i20 += n;
    o->i24 = (CriBitsGetPos(o->bits) + 7) / 8;
    o->i28 += take;
    o->i2c += n;
    o->i38 += n;
    if (o->i34 >= 0 && o->i38 >= o->i34) {
        if (o->cb44) {
            o->cb44(o->arg48);
        }
    }
    if (o->i28 >= lim) {
        o->state = 3;
    }
}

/* Same body as CriSplitSpan (cri_err.c) and func_0204e67c (cri_ahx_bitrd.c), on CriPair. */
void func_0204df00(CriPair *src, int limit, CriPair *a, CriPair *b) {
    int len = src->n;
    char *p = src->p;
    a->p = p;
    a->n = len;
    b->n = len;
    if (a->n > limit) {
        a->n = limit;
    }
    b->n = b->n - a->n;
    if (b->n == 0) {
        b->p = 0;
    } else {
        b->p = (char *) a->p + a->n;
    }
}

void CriPlayAdvance(CriPlay *o) {
    int s = o->state;
    if (s == 2) {
        CriPlayAdvanceState2(o);
    } else if (s == 1) {
        CriPlayAdvanceState1(o);
    }
}
int func_0204df6c(CriPlay *o) {
    return o->i24;
}
int func_0204df74(CriPlay *o) {
    return o->i28;
}
void func_0204df7c(CriPlay *o, void (*cb)(int, int, int, int), int arg) {
    o->cb4c = cb;
    o->arg50 = arg;
}
int func_0204df88(CriPlay *o) {
    return func_0204b2dc(o->dec);
}
int func_0204df98(CriPlay *o) {
    return func_0204b2e8(o->dec);
}
int func_0204dfa8(CriPlay *o) {
    return func_0204b314(o->dec);
}
void func_0204dfb8(CriPlay *o, int v) {
    o->i30 = v;
}
void func_0204dfc0(CriPlay *o) {
    o->i0c = 1;
}
void func_0204dfcc(int *a, int *b) {
    if (a) {
        *a = (int) data_020af610.table;
    }
    if (b) {
        *b = data_020af610.size;
    }
}

char *data_02218f30;

char *data_02218f34;

int data_02218f3c;

const int data_0209e424[33] = {
    0x0,       0x1,       0x3,        0x7,        0xf,        0x1f,       0x3f,     0x7f,      0xff,
    0x1ff,     0x3ff,     0x7ff,      0xfff,      0x1fff,     0x3fff,     0x7fff,   0xffff,    0x1ffff,
    0x3ffff,   0x7ffff,   0xfffff,    0x1fffff,   0x3fffff,   0x7fffff,   0xffffff, 0x1ffffff, 0x3ffffff,
    0x7ffffff, 0xfffffff, 0x1fffffff, 0x3fffffff, 0x7fffffff, 0xffffffff,
};
