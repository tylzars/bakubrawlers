/* CRI middleware, 0x020450a4-0x02045f90 */
#include "cri_state.h"

typedef struct CriRing {
    void *vt;           /* 0x00 */
    int used;           /* 0x04 */
    void *p8;           /* 0x08 */
    int c, d10;         /* 0x0c, 0x10 */
    int rd, wr;         /* 0x14, 0x18 */
    char *buf;          /* 0x1c */
    int size;           /* 0x20 */
    int extra;          /* 0x24 */
    int tot28, tot2c, tot30, tot34;
    void (*cb)(void *, int);   /* 0x38 */
    void *cbarg;        /* 0x3c */
    void (*peek)(void *, void *);  /* 0x40 */
    void *peekarg;      /* 0x44 */
} CriRing;

typedef struct CriSpan {
    char *ptr;
    int len;
} CriSpan;

/* 0x24-byte object (6-entry pool) */
typedef struct CriBuf {
    void *vt;           /* 0x00 */
    int used;           /* 0x04 */
    void *p8;           /* 0x08 */
    int c, d10;         /* 0x0c, 0x10 */
    char *buf;          /* 0x14 */
    int size;           /* 0x18 */
    void (*cb)(void *, int);   /* 0x1c */
    void *cbarg;        /* 0x20 */
} CriBuf;

extern char gPool3[0x240];     /* 0x022170f0 */
extern int gPool3Count;        /* 0x022170ec */
typedef struct CriUuid {
    unsigned int d1;
    unsigned short d2, d3;
    unsigned char d4[8];
} CriUuid;
const CriUuid data_0209e378 = {0xdd9eee41, 0x1679, 0x11d2, {0x93, 0x6c, 0x00, 0x60, 0x08, 0x94, 0x48, 0xbc}};

typedef struct CriBufVt {
    void *unk00[3];
    void (*unk0c)(CriBuf *);
    void *(*unk10)(CriBuf *);
    void (*unk14)(CriBuf *);
    void (*unk18)(CriBuf *, int, int, CriSpan *);
    void (*unk1c)(CriBuf *, int, CriSpan *);
    void (*unk20)(CriBuf *, int, CriSpan *);
    int (*unk24)(CriBuf *, int);
    int (*unk28)(CriBuf *, int, int, int *);
    void (*unk2c)(CriBuf *, void (*)(void *, int), void *);
} CriBufVt;
extern CriBufVt data_020ad4a0;
extern void CriRingSendJoinedText(const char *, const char *);
extern void *CopyBytes(void *, void *, int);
extern void *memset(void *, int, int);
extern void CriSendText(const char *);
extern void CriCopyString(char *, int, const char *);
extern void CriAppendString(char *, int, const char *);
extern void func_02045f10(void);
extern void func_02045f38(void);
extern void func_02045f60(void);
extern void func_02045f6c(void);
extern void CriLockEnter1(void);
extern void CriLockLeave1(void);

extern void CriRingCommitSpan(CriRing *, int, CriSpan *);
extern void CriRingPutBackSpanNoLock(CriRing *, int, CriSpan *);
extern int CriRingCanGetNoLock(CriRing *, int, int, int *);
extern void *CriRingGetBufNoLock(CriRing *);
extern int CriRingGetSizeNoLock(CriRing *);
extern int CriRingGetExtraNoLock(CriRing *);
extern void func_0204568c(const char *);
extern void CriBufDefaultCallback(void);
extern void CriBufSendJoinedText(const char *, const char *);
extern void CriBufPoolAddRefNoLock(void);
extern void CriBufPoolReleaseRefNoLock(void);
extern CriBuf *CriBufAllocNoLock(char *, int);
extern void CriBufDeallocNoLock(CriBuf *);
extern void *func_02045928(CriBuf *);
extern void CriBufSetCallbackNoLock(CriBuf *, void (*)(void *, int), void *);
extern void CriBufResetNoLock(CriBuf *);
extern int CriBufGetSideBytesNoLock(CriBuf *, int);
extern void CriBufGetSpanNoLock(CriBuf *, int, int, CriSpan *);
extern void func_02045c58(CriBuf *, int, CriSpan *);
extern void CriBufPutBackSpanNoLock(CriBuf *, int, CriSpan *);
extern int CriBufCanGetNoLock(CriBuf *, int, int, int *);
extern void func_02045f90(void);

CriLock gLock;
CriBuf gBufs[6];
int gBufCount;

/* mode 1 adds s->len to c (what CriRingCanGet mode 1 offers, after mirroring the span into the extra area), mode 0
   to d10 (mode 0); any other mode clears s. */
void CriRingCommitSpan(CriRing *r, int mode, CriSpan *s) {
    if (r == 0) {
        CriRingSendJoinedText("E2004090213", " : NULL pointer is passed.");
        return;
    }
    if (r->used == 0) {
        CriRingSendJoinedText("E2004090214", " : Specified handle is invalid.");
        return;
    }
    if (s->len <= 0) {
        return;
    }
    if (s->ptr == 0) {
        return;
    }
    if (mode == 1) {
        int off, lim;
        if (r->peek != 0) {
            r->peek(r->peekarg, s);
        }
        off = (int) s->ptr - (int) r->buf;
        lim = r->extra;
        if (off < lim) {
            int n = s->len;
            if (n >= lim - off) {
                n = lim - off;
            }
            CopyBytes(r->buf + (r->size + off), s->ptr, n);
        }
        off = (int) s->ptr - (int) r->buf + s->len;
        if (off > (int) r->size) {
            int n = s->len;
            int ex = off - (int) r->size;
            if (n >= ex) {
                n = ex;
            }
            CopyBytes(r->buf, r->buf + (off - n), n);
        }
        func_02045f60();
        r->c = r->c + s->len;
        r->tot34 = r->tot34 + s->len;
        func_02045f6c();
    } else if (mode == 0) {
        func_02045f60();
        r->d10 = r->d10 + s->len;
        r->tot2c = r->tot2c + s->len;
        func_02045f6c();
    } else {
        func_02045f60();
        s->len = 0;
        s->ptr = 0;
        func_02045f6c();
        if (r->cb != 0) {
            r->cb(r->cbarg, -3);
        }
    }
}

void CriRingPutBackSpan(CriRing *r, int mode, CriSpan *s) {
    func_02045f60();
    CriRingPutBackSpanNoLock(r, mode, s);
    func_02045f6c();
}

void CriRingPutBackSpanNoLock(CriRing *r, int mode, CriSpan *s) {
    char *ptr;
    int size;
    if (r == 0) {
        CriRingSendJoinedText("E2004090215", " : NULL pointer is passed.");
        return;
    }
    if (r->used == 0) {
        CriRingSendJoinedText("E2004090216", " : Specified handle is invalid.");
        return;
    }
    size = r->size;
    if (size == 0) {
        CriRingSendJoinedText("E2004090220", " : Illegal buffer size.");
        return;
    }
    if (s->len <= 0) {
        return;
    }
    ptr = s->ptr;
    if (ptr == 0) {
        return;
    }
    if (mode == 0) {
        unsigned a = (r->rd + size - s->len) % size;
        unsigned b = (ptr - r->buf) % size;
        if (a == b) {
            r->rd = a;
            r->d10 = r->d10 + s->len;
        } else if (r->cb != 0) {
            r->cb(r->cbarg, -3);
        }
        r->tot28 = r->tot28 - s->len;
    } else if (mode == 1) {
        unsigned a = (r->wr + size - s->len) % size;
        unsigned b = (ptr - r->buf) % size;
        if (a == b) {
            r->wr = a;
            r->c = r->c + s->len;
        } else if (r->cb != 0) {
            r->cb(r->cbarg, -3);
        }
        r->tot30 = r->tot30 - s->len;
    } else {
        s->len = 0;
        s->ptr = 0;
        if (r->cb != 0) {
            r->cb(r->cbarg, -3);
        }
    }
}

/* *out = the count available for mode, at most max; returns TRUE when that is max. */
int CriRingCanGet(CriRing *r, int mode, int max, int *out) {
    int v;
    func_02045f60();
    v = CriRingCanGetNoLock(r, mode, max, out);
    func_02045f6c();
    return v;
}

int CriRingCanGetNoLock(CriRing *r, int mode, int max, int *out) {
    int n;
    if (r == 0) {
        CriRingSendJoinedText("E2004090217", " : NULL pointer is passed.");
        return 0;
    }
    if (r->used == 0) {
        CriRingSendJoinedText("E2004090218", " : Specified handle is invalid.");
        return 0;
    }
    if (mode == 0) {
        n = r->d10;
        if (n >= r->extra + (r->size - r->rd)) {
            n = r->extra + (r->size - r->rd);
        }
        if (n >= max) {
            n = max;
        }
    } else if (mode == 1) {
        n = r->c;
        if (n >= r->extra + (r->size - r->wr)) {
            n = r->extra + (r->size - r->wr);
        }
        if (n >= max) {
            n = max;
        }
    } else {
        n = 0;
        if (r->cb != 0) {
            r->cb(r->cbarg, -3);
        }
    }
    *out = n;
    return n == max;
}

void *CriRingGetBuf(CriRing *r) {
    void *v;
    func_02045f60();
    v = CriRingGetBufNoLock(r);
    func_02045f6c();
    return v;
}

void *CriRingGetBufNoLock(CriRing *r) {
    if (r == 0) {
        CriRingSendJoinedText("E2004090221", " : NULL pointer is passed.");
        return 0;
    }
    if (r->used != 0) {
        return r->buf;
    }
    CriRingSendJoinedText("E2004090222", " : Specified handle is invalid.");
    return 0;
}

int CriRingGetSize(CriRing *r) {
    int v;
    func_02045f60();
    v = CriRingGetSizeNoLock(r);
    func_02045f6c();
    return v;
}

int CriRingGetSizeNoLock(CriRing *r) {
    if (r == 0) {
        CriRingSendJoinedText("E2004090223", " : NULL pointer is passed.");
        return 0;
    }
    if (r->used != 0) {
        return r->size;
    }
    CriRingSendJoinedText("E2004090224", " : Specified handle is invalid.");
    return 0;
}

int CriRingGetExtra(CriRing *r) {
    int v;
    func_02045f60();
    v = CriRingGetExtraNoLock(r);
    func_02045f6c();
    return v;
}

int CriRingGetExtraNoLock(CriRing *r) {
    if (r == 0) {
        CriRingSendJoinedText("E2004090225", " : NULL pointer is passed.");
        return 0;
    }
    if (r->used != 0) {
        return r->extra;
    }
    CriRingSendJoinedText("E2004090226", " : Specified handle is invalid.");
    return 0;
}

void CriBufDealloc(CriBuf *b);
void *func_02045904(CriBuf *b);
void CriBufReset(CriBuf *b);
void CriBufGetSpan(CriBuf *b, int mode, int max, CriSpan *s);
void CriBufPutBackSpan(CriBuf *b, int mode, CriSpan *s);
void func_02045c2c(CriBuf *b, int mode, CriSpan *s);
int CriBufGetSideBytes(CriBuf *b, int w);
int CriBufCanGet(CriBuf *b, int mode, int max, int *out);
void CriBufSetCallback(CriBuf *b, void (*cb)(void *, int), void *arg);
CriBufVt data_020ad4a0 = {
    {0},           CriBufDealloc,      func_02045904, CriBufReset,       CriBufGetSpan, CriBufPutBackSpan,
    func_02045c2c, CriBufGetSideBytes, CriBufCanGet,  CriBufSetCallback,
};

void func_0204568c(const char *s) {
    CriSendText(s);
}

void CriBufDefaultCallback(void) {
    func_0204568c("SJMEM Error");
}

void CriBufSendJoinedText(const char *a, const char *b) {
    char buf[64];
    CriCopyString(buf, 64, a);
    CriAppendString(buf, 64, b);
    func_0204568c(buf);
}

void CriBufPoolAddRef(void) {
    func_02045f10();
    func_02045f60();
    CriBufPoolAddRefNoLock();
    func_02045f6c();
}

void CriBufPoolAddRefNoLock(void) {
    if (gBufCount == 0) {
        __clear(gBufs, sizeof(gBufs));
    }
    gBufCount++;
}

void CriBufPoolReleaseRef(void) {
    func_02045f60();
    CriBufPoolReleaseRefNoLock();
    func_02045f6c();
    func_02045f38();
}

void CriBufPoolReleaseRefNoLock(void) {
    if (--gBufCount == 0) {
        __clear(gBufs, sizeof(gBufs));
    }
}

CriBuf *CriBufAlloc(char *buf, int size) {
    CriBuf *b;
    func_02045f60();
    b = CriBufAllocNoLock(buf, size);
    func_02045f6c();
    return b;
}

CriBuf *CriBufAllocNoLock(char *buf, int size) {
    int i;
    CriBuf *b;
    for (i = 0; i < 6; i++) {
        if (gBufs[i].used == 0) {
            break;
        }
    }
    if (i == 6) {
        return 0;
    }
    b = &gBufs[i];
    b->used = 1;
    b->vt = &data_020ad4a0;
    b->buf = buf;
    b->size = size;
    b->p8 = (void *) &data_0209e378;
    b->cb = (void (*)(void *, int)) CriBufDefaultCallback;
    b->cbarg = b;
    CriBufResetNoLock(b);
    return b;
}

void CriBufDealloc(CriBuf *b) {
    func_02045f60();
    CriBufDeallocNoLock(b);
    func_02045f6c();
}

void CriBufDeallocNoLock(CriBuf *b) {
    if (b == 0) {
        CriBufSendJoinedText("E2004090231", " : NULL pointer is passed.");
        return;
    }
    if (b->used == 0) {
        CriBufSendJoinedText("E2004090232", " : Specified handle is invalid.");
        return;
    }
    memset(b, 0, 0x24);
    b->used = 0;
}

void *func_02045904(CriBuf *b) {
    void *v;
    func_02045f60();
    v = func_02045928(b);
    func_02045f6c();
    return v;
}

void *func_02045928(CriBuf *b) {
    if (b == 0) {
        CriBufSendJoinedText("E2004090233", " : NULL pointer is passed.");
        return 0;
    }
    if (b->used != 0) {
        return b->p8;
    }
    CriBufSendJoinedText("E2004090234", " : Specified handle is invalid.");
    return 0;
}

void CriBufSetCallback(CriBuf *b, void (*cb)(void *, int), void *arg) {
    func_02045f60();
    CriBufSetCallbackNoLock(b, cb, arg);
    func_02045f6c();
}

void CriBufSetCallbackNoLock(CriBuf *b, void (*cb)(void *, int), void *arg) {
    if (b == 0) {
        CriBufSendJoinedText("E2004090235", " : NULL pointer is passed.");
        return;
    }
    if (b->used != 0) {
        b->cb = cb;
        b->cbarg = arg;
        return;
    }
    CriBufSendJoinedText("E2004090236", " : Specified handle is invalid.");
}

void CriBufReset(CriBuf *b) {
    func_02045f60();
    CriBufResetNoLock(b);
    func_02045f6c();
}

void CriBufResetNoLock(CriBuf *b) {
    if (b == 0) {
        CriBufSendJoinedText("E2004090237", " : NULL pointer is passed.");
        return;
    }
    if (b->used == 0) {
        CriBufSendJoinedText("E2004090238", " : Specified handle is invalid.");
        return;
    }
    b->c = b->size;
    b->d10 = 0;
}

int CriBufGetSideBytes(CriBuf *b, int w) {
    int v;
    func_02045f60();
    v = CriBufGetSideBytesNoLock(b, w);
    func_02045f6c();
    return v;
}

int CriBufGetSideBytesNoLock(CriBuf *b, int w) {
    if (b == 0) {
        CriBufSendJoinedText("E2004090239", " : NULL pointer is passed.");
        return 0;
    }
    if (b->used == 0) {
        CriBufSendJoinedText("E2004090240", " : Specified handle is invalid.");
        return 0;
    }
    if (w == 1) {
        return b->c;
    }
    if (w == 0) {
        return 0;
    }
    if (b->cb != 0) {
        b->cb(b->cbarg, -3);
    }
    return 0;
}

void CriBufGetSpan(CriBuf *b, int mode, int max, CriSpan *s) {
    func_02045f60();
    CriBufGetSpanNoLock(b, mode, max, s);
    func_02045f6c();
}

void CriBufGetSpanNoLock(CriBuf *b, int mode, int max, CriSpan *s) {
    if (b == 0) {
        CriBufSendJoinedText("E2004090241", " : NULL pointer is passed.");
        return;
    }
    if (b->used == 0) {
        CriBufSendJoinedText("E2004090242", " : Specified handle is invalid.");
        return;
    }
    if (mode == 0) {
        s->len = 0;
        s->ptr = 0;
        return;
    }
    if (mode == 1) {
        int n = b->c;
        if (n >= max) {
            n = max;
        }
        s->len = n;
        s->ptr = b->buf + b->d10;
        b->d10 = b->d10 + s->len;
        b->c = b->c - s->len;
        return;
    }
    s->len = 0;
    s->ptr = 0;
    if (b->cb != 0) {
        b->cb(b->cbarg, -3);
    }
}

void func_02045c2c(CriBuf *b, int mode, CriSpan *s) {
    func_02045f60();
    func_02045c58(b, mode, s);
    func_02045f6c();
}

void func_02045c58(CriBuf *b, int mode, CriSpan *s) {
    if (b == 0) {
        CriBufSendJoinedText("E2004090243", " : NULL pointer is passed.");
        return;
    }
    if (b->used == 0) {
        CriBufSendJoinedText("E2004090244", " : Specified handle is invalid.");
        return;
    }
    if (s->len <= 0) {
        return;
    }
    if (s->ptr == 0) {
        return;
    }
    if (!(mode != 0 && mode != 1)) {
        return;
    }
    s->len = 0;
    s->ptr = 0;
    if (b->cb != 0) {
        b->cb(b->cbarg, -3);
    }
}

void CriBufPutBackSpan(CriBuf *b, int mode, CriSpan *s) {
    func_02045f60();
    CriBufPutBackSpanNoLock(b, mode, s);
    func_02045f6c();
}

void CriBufPutBackSpanNoLock(CriBuf *b, int mode, CriSpan *s) {
    int d;
    if (b == 0) {
        CriBufSendJoinedText("E2004090245", " : NULL pointer is passed.");
        return;
    }
    if (b->used == 0) {
        CriBufSendJoinedText("E2004090246", " : Specified handle is invalid.");
        return;
    }
    if (s->len <= 0) {
        return;
    }
    if (s->ptr == 0) {
        return;
    }
    if (mode == 0) {
        if (b->cb != 0) {
            b->cb(b->cbarg, -3);
        }
        return;
    }
    if (mode == 1) {
        d = b->d10 - s->len;
        if (d <= 0) {
            d = 0;
        }
        b->d10 = d;
        b->c = b->size < b->c + s->len ? b->size : b->c + s->len;
        if (d != (int) s->ptr - (int) b->buf && b->cb != 0) {
            b->cb(b->cbarg, -3);
        }
        return;
    }
    s->len = 0;
    s->ptr = 0;
    if (b->cb != 0) {
        b->cb(b->cbarg, -3);
    }
}

/* *out = the count available for mode, at most max; returns TRUE when that is max. */
int CriBufCanGet(CriBuf *b, int mode, int max, int *out) {
    int v;
    func_02045f60();
    v = CriBufCanGetNoLock(b, mode, max, out);
    func_02045f6c();
    return v;
}

int CriBufCanGetNoLock(CriBuf *b, int mode, int max, int *out) {
    int n;
    if (b == 0) {
        CriBufSendJoinedText("E2004090247", " : NULL pointer is passed.");
        return 0;
    }
    if (b->used == 0) {
        CriBufSendJoinedText("E2004090248", " : Specified handle is invalid.");
        return 0;
    }
    if (mode == 0) {
        n = 0;
    } else if (mode == 1) {
        n = b->c;
        if (n >= max) {
            n = max;
        }
    } else {
        n = 0;
        if (b->cb != 0) {
            b->cb(b->cbarg, -3);
        }
    }
    *out = n;
    return n == max;
}

void func_02045f10(void) {
    gLock.cnt++;
    if (gLock.cnt == 1) {
        gLock.f4 = 0;
    }
}

void func_02045f38(void) {
    gLock.cnt--;
    if (gLock.cnt == 0) {
        gLock.f4 = 0;
    }
}

void func_02045f60(void) {
    CriLockEnter1();
}

void func_02045f6c(void) {
    CriLockLeave1();
}

void func_02045f78(void) {
    func_02045f10();
    func_02045f60();
    func_02045f90();
    func_02045f6c();
}
