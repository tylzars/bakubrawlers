/* CRI middleware */
#include "cri_state.h"
#include "cri_sj.h"
#include "cri_ring.h"
#include "cri_ring2.h"
#include "cri_misc_tail.h"
#include "cri_err.h"

/* 0x24-byte object (6-entry pool) */

const CriUuid gCriBufUuid = {0xdd9eee41, 0x1679, 0x11d2, {0x93, 0x6c, 0x00, 0x60, 0x08, 0x94, 0x48, 0xbc}};

typedef struct CriBufVt {
    void *unk00[3];
    void (*mDealloc)(CriBuf *);
    void *(*mGetUuid)(CriBuf *);
    void (*mReset)(CriBuf *);
    void (*mGetSpan)(CriBuf *, int, int, CriSpan *);
    void (*mPutBackSpan)(CriBuf *, int, CriSpan *);
    void (*mCommitSpan)(CriBuf *, int, CriSpan *);
    int (*mGetSideBytes)(CriBuf *, int);
    int (*mCanGet)(CriBuf *, int, int, int *);
    void (*mSetCallback)(CriBuf *, void (*)(void *, int), void *);
} CriBufVt;
extern CriBufVt gCriBufVt;
extern void *CopyBytes(void *, void *, int);
extern void *memset(void *, int, int);

extern void CriRingPutBackSpanNoLock(CriRing *, int, CriSpan *);
extern int CriRingCanGetNoLock(CriRing *, int, int, int *);
extern void *CriRingGetBufNoLock(CriRing *);
extern int CriRingGetSizeNoLock(CriRing *);
extern int CriRingGetExtraNoLock(CriRing *);
extern void CriBufDefaultCallback(void);
extern void CriBufSendJoinedText(const char *, const char *);
extern void CriBufPoolAddRefNoLock(void);
extern void CriBufPoolReleaseRefNoLock(void);
extern CriBuf *CriBufAllocNoLock(char *, int);
extern void CriBufDeallocNoLock(CriBuf *);
extern void *CriBufGetUuidNoLock(CriBuf *);
extern void CriBufSetCallbackNoLock(CriBuf *, void (*)(void *, int), void *);
extern void CriBufResetNoLock(CriBuf *);
extern int CriBufGetSideBytesNoLock(CriBuf *, int);
extern void CriBufGetSpanNoLock(CriBuf *, int, int, CriSpan *);
extern void CriBufCommitSpanNoLock(CriBuf *, int, CriSpan *);
extern void CriBufPutBackSpanNoLock(CriBuf *, int, CriSpan *);
extern int CriBufCanGetNoLock(CriBuf *, int, int, int *);

CriLock gLock;
CriBuf gBufs[6];
int gBufCount;

/* mode 1 adds s->len to mDataBytes (what CriRingCanGet mode 1 offers, after mirroring the span into the extra area), mode 0
   to mFreeBytes (mode 0); any other mode clears s. */
void CriRingCommitSpan(CriRing *ring, int mode, CriSpan *span) {
    if (ring == 0) {
        CriRingSendJoinedText("E2004090213", " : NULL pointer is passed.");
        return;
    }
    if (ring->used == 0) {
        CriRingSendJoinedText("E2004090214", " : Specified handle is invalid.");
        return;
    }
    if (span->len <= 0) {
        return;
    }
    if (span->ptr == 0) {
        return;
    }
    if (mode == 1) {
        int offset, limit;
        if (ring->mCommitCallback != 0) {
            ring->mCommitCallback(ring->mCommitArg, span);
        }
        offset = (int) span->ptr - (int) ring->buf;
        limit = ring->extra;
        if (offset < limit) {
            int len = span->len;
            if (len >= limit - offset) {
                len = limit - offset;
            }
            CopyBytes(ring->buf + (ring->size + offset), span->ptr, len);
        }
        offset = (int) span->ptr - (int) ring->buf + span->len;
        if (offset > (int) ring->size) {
            int len = span->len;
            int excess = offset - (int) ring->size;
            if (len >= excess) {
                len = excess;
            }
            CopyBytes(ring->buf, ring->buf + (offset - len), len);
        }
        CriSjLockEnter();
        ring->mDataBytes = ring->mDataBytes + span->len;
        ring->mTotalDataCommitted = ring->mTotalDataCommitted + span->len;
        CriSjLockLeave();
    } else if (mode == 0) {
        CriSjLockEnter();
        ring->mFreeBytes = ring->mFreeBytes + span->len;
        ring->mTotalFreeCommitted = ring->mTotalFreeCommitted + span->len;
        CriSjLockLeave();
    } else {
        CriSjLockEnter();
        span->len = 0;
        span->ptr = 0;
        CriSjLockLeave();
        if (ring->mErrorCallback != 0) {
            ring->mErrorCallback(ring->mErrorArg, -3);
        }
    }
}

void CriRingPutBackSpan(CriRing *ring, int mode, CriSpan *span) {
    CriSjLockEnter();
    CriRingPutBackSpanNoLock(ring, mode, span);
    CriSjLockLeave();
}

void CriRingPutBackSpanNoLock(CriRing *ring, int mode, CriSpan *span) {
    char *data;
    int size;
    if (ring == 0) {
        CriRingSendJoinedText("E2004090215", " : NULL pointer is passed.");
        return;
    }
    if (ring->used == 0) {
        CriRingSendJoinedText("E2004090216", " : Specified handle is invalid.");
        return;
    }
    size = ring->size;
    if (size == 0) {
        CriRingSendJoinedText("E2004090220", " : Illegal buffer size.");
        return;
    }
    if (span->len <= 0) {
        return;
    }
    data = span->ptr;
    if (data == 0) {
        return;
    }
    if (mode == 0) {
        unsigned newPos = (ring->mFreePos + size - span->len) % size;
        unsigned spanPos = (data - ring->buf) % size;
        if (newPos == spanPos) {
            ring->mFreePos = newPos;
            ring->mFreeBytes = ring->mFreeBytes + span->len;
        } else if (ring->mErrorCallback != 0) {
            ring->mErrorCallback(ring->mErrorArg, -3);
        }
        ring->mTotalFreeTaken = ring->mTotalFreeTaken - span->len;
    } else if (mode == 1) {
        unsigned newPos = (ring->mDataPos + size - span->len) % size;
        unsigned spanPos = (data - ring->buf) % size;
        if (newPos == spanPos) {
            ring->mDataPos = newPos;
            ring->mDataBytes = ring->mDataBytes + span->len;
        } else if (ring->mErrorCallback != 0) {
            ring->mErrorCallback(ring->mErrorArg, -3);
        }
        ring->mTotalDataTaken = ring->mTotalDataTaken - span->len;
    } else {
        span->len = 0;
        span->ptr = 0;
        if (ring->mErrorCallback != 0) {
            ring->mErrorCallback(ring->mErrorArg, -3);
        }
    }
}

/* *out = the count available for mode, at most max; returns TRUE when that is max. */
int CriRingCanGet(CriRing *ring, int mode, int max, int *out) {
    int full;
    CriSjLockEnter();
    full = CriRingCanGetNoLock(ring, mode, max, out);
    CriSjLockLeave();
    return full;
}

int CriRingCanGetNoLock(CriRing *ring, int mode, int max, int *out) {
    int count;
    if (ring == 0) {
        CriRingSendJoinedText("E2004090217", " : NULL pointer is passed.");
        return 0;
    }
    if (ring->used == 0) {
        CriRingSendJoinedText("E2004090218", " : Specified handle is invalid.");
        return 0;
    }
    if (mode == 0) {
        count = ring->mFreeBytes;
        if (count >= ring->extra + (ring->size - ring->mFreePos)) {
            count = ring->extra + (ring->size - ring->mFreePos);
        }
        if (count >= max) {
            count = max;
        }
    } else if (mode == 1) {
        count = ring->mDataBytes;
        if (count >= ring->extra + (ring->size - ring->mDataPos)) {
            count = ring->extra + (ring->size - ring->mDataPos);
        }
        if (count >= max) {
            count = max;
        }
    } else {
        count = 0;
        if (ring->mErrorCallback != 0) {
            ring->mErrorCallback(ring->mErrorArg, -3);
        }
    }
    *out = count;
    return count == max;
}

void *CriRingGetBuf(void *ring) {
    void *buf;
    CriSjLockEnter();
    buf = CriRingGetBufNoLock(ring);
    CriSjLockLeave();
    return buf;
}

void *CriRingGetBufNoLock(CriRing *ring) {
    if (ring == 0) {
        CriRingSendJoinedText("E2004090221", " : NULL pointer is passed.");
        return 0;
    }
    if (ring->used != 0) {
        return ring->buf;
    }
    CriRingSendJoinedText("E2004090222", " : Specified handle is invalid.");
    return 0;
}

int CriRingGetSize(void *ring) {
    int size;
    CriSjLockEnter();
    size = CriRingGetSizeNoLock(ring);
    CriSjLockLeave();
    return size;
}

int CriRingGetSizeNoLock(CriRing *ring) {
    if (ring == 0) {
        CriRingSendJoinedText("E2004090223", " : NULL pointer is passed.");
        return 0;
    }
    if (ring->used != 0) {
        return ring->size;
    }
    CriRingSendJoinedText("E2004090224", " : Specified handle is invalid.");
    return 0;
}

int CriRingGetExtra(void *ring) {
    int extra;
    CriSjLockEnter();
    extra = CriRingGetExtraNoLock(ring);
    CriSjLockLeave();
    return extra;
}

int CriRingGetExtraNoLock(CriRing *ring) {
    if (ring == 0) {
        CriRingSendJoinedText("E2004090225", " : NULL pointer is passed.");
        return 0;
    }
    if (ring->used != 0) {
        return ring->extra;
    }
    CriRingSendJoinedText("E2004090226", " : Specified handle is invalid.");
    return 0;
}

void CriBufDealloc(CriBuf *mem);
void *CriBufGetUuid(CriBuf *mem);
void CriBufReset(CriBuf *mem);
void CriBufGetSpan(CriBuf *mem, int mode, int max, CriSpan *span);
void CriBufPutBackSpan(CriBuf *mem, int mode, CriSpan *span);
void CriBufCommitSpan(CriBuf *mem, int mode, CriSpan *span);
int CriBufGetSideBytes(CriBuf *mem, int side);
int CriBufCanGet(CriBuf *mem, int mode, int max, int *out);
void CriBufSetCallback(CriBuf *mem, void (*callback)(void *, int), void *callbackArg);
CriBufVt gCriBufVt = {
    {0},           CriBufDealloc,     CriBufGetUuid,    CriBufReset,
    CriBufGetSpan, CriBufPutBackSpan, CriBufCommitSpan, CriBufGetSideBytes,
    CriBufCanGet,  CriBufSetCallback,
};

void CriSjSendText(const char *msg) {
    CriSendText(msg);
}

void CriBufDefaultCallback(void) {
    CriSjSendText("SJMEM Error");
}

void CriBufSendJoinedText(const char *code, const char *msg) {
    char buf[64];
    CriCopyString(buf, 64, code);
    CriAppendString(buf, 64, msg);
    CriSjSendText(buf);
}

void CriBufPoolAddRef(void) {
    CriSjLockAddRef();
    CriSjLockEnter();
    CriBufPoolAddRefNoLock();
    CriSjLockLeave();
}

void CriBufPoolAddRefNoLock(void) {
    if (gBufCount == 0) {
        __clear(gBufs, sizeof(gBufs));
    }
    gBufCount++;
}

void CriBufPoolReleaseRef(void) {
    CriSjLockEnter();
    CriBufPoolReleaseRefNoLock();
    CriSjLockLeave();
    CriSjLockReleaseRef();
}

void CriBufPoolReleaseRefNoLock(void) {
    if (--gBufCount == 0) {
        __clear(gBufs, sizeof(gBufs));
    }
}

void *CriBufAlloc(char *buf, int size) {
    CriBuf *mem;
    CriSjLockEnter();
    mem = CriBufAllocNoLock(buf, size);
    CriSjLockLeave();
    return mem;
}

CriBuf *CriBufAllocNoLock(char *buf, int size) {
    int i;
    CriBuf *mem;
    for (i = 0; i < 6; i++) {
        if (gBufs[i].used == 0) {
            break;
        }
    }
    if (i == 6) {
        return 0;
    }
    mem = &gBufs[i];
    mem->used = 1;
    mem->vt = &gCriBufVt;
    mem->buf = buf;
    mem->size = size;
    mem->mUuid = (void *) &gCriBufUuid;
    mem->mErrorCallback = (void (*)(void *, int)) CriBufDefaultCallback;
    mem->mErrorArg = mem;
    CriBufResetNoLock(mem);
    return mem;
}

void CriBufDealloc(CriBuf *mem) {
    CriSjLockEnter();
    CriBufDeallocNoLock(mem);
    CriSjLockLeave();
}

void CriBufDeallocNoLock(CriBuf *mem) {
    if (mem == 0) {
        CriBufSendJoinedText("E2004090231", " : NULL pointer is passed.");
        return;
    }
    if (mem->used == 0) {
        CriBufSendJoinedText("E2004090232", " : Specified handle is invalid.");
        return;
    }
    memset(mem, 0, 0x24);
    mem->used = 0;
}

void *CriBufGetUuid(CriBuf *mem) {
    void *uuid;
    CriSjLockEnter();
    uuid = CriBufGetUuidNoLock(mem);
    CriSjLockLeave();
    return uuid;
}

void *CriBufGetUuidNoLock(CriBuf *mem) {
    if (mem == 0) {
        CriBufSendJoinedText("E2004090233", " : NULL pointer is passed.");
        return 0;
    }
    if (mem->used != 0) {
        return mem->mUuid;
    }
    CriBufSendJoinedText("E2004090234", " : Specified handle is invalid.");
    return 0;
}

void CriBufSetCallback(CriBuf *mem, void (*callback)(void *, int), void *callbackArg) {
    CriSjLockEnter();
    CriBufSetCallbackNoLock(mem, callback, callbackArg);
    CriSjLockLeave();
}

void CriBufSetCallbackNoLock(CriBuf *mem, void (*callback)(void *, int), void *callbackArg) {
    if (mem == 0) {
        CriBufSendJoinedText("E2004090235", " : NULL pointer is passed.");
        return;
    }
    if (mem->used != 0) {
        mem->mErrorCallback = callback;
        mem->mErrorArg = callbackArg;
        return;
    }
    CriBufSendJoinedText("E2004090236", " : Specified handle is invalid.");
}

void CriBufReset(CriBuf *mem) {
    CriSjLockEnter();
    CriBufResetNoLock(mem);
    CriSjLockLeave();
}

void CriBufResetNoLock(CriBuf *mem) {
    if (mem == 0) {
        CriBufSendJoinedText("E2004090237", " : NULL pointer is passed.");
        return;
    }
    if (mem->used == 0) {
        CriBufSendJoinedText("E2004090238", " : Specified handle is invalid.");
        return;
    }
    mem->mDataBytes = mem->size;
    mem->mReadPos = 0;
}

int CriBufGetSideBytes(CriBuf *mem, int side) {
    int bytes;
    CriSjLockEnter();
    bytes = CriBufGetSideBytesNoLock(mem, side);
    CriSjLockLeave();
    return bytes;
}

int CriBufGetSideBytesNoLock(CriBuf *mem, int side) {
    if (mem == 0) {
        CriBufSendJoinedText("E2004090239", " : NULL pointer is passed.");
        return 0;
    }
    if (mem->used == 0) {
        CriBufSendJoinedText("E2004090240", " : Specified handle is invalid.");
        return 0;
    }
    if (side == 1) {
        return mem->mDataBytes;
    }
    if (side == 0) {
        return 0;
    }
    if (mem->mErrorCallback != 0) {
        mem->mErrorCallback(mem->mErrorArg, -3);
    }
    return 0;
}

void CriBufGetSpan(CriBuf *mem, int mode, int max, CriSpan *span) {
    CriSjLockEnter();
    CriBufGetSpanNoLock(mem, mode, max, span);
    CriSjLockLeave();
}

void CriBufGetSpanNoLock(CriBuf *mem, int mode, int max, CriSpan *span) {
    if (mem == 0) {
        CriBufSendJoinedText("E2004090241", " : NULL pointer is passed.");
        return;
    }
    if (mem->used == 0) {
        CriBufSendJoinedText("E2004090242", " : Specified handle is invalid.");
        return;
    }
    if (mode == 0) {
        span->len = 0;
        span->ptr = 0;
        return;
    }
    if (mode == 1) {
        int len = mem->mDataBytes;
        if (len >= max) {
            len = max;
        }
        span->len = len;
        span->ptr = mem->buf + mem->mReadPos;
        mem->mReadPos = mem->mReadPos + span->len;
        mem->mDataBytes = mem->mDataBytes - span->len;
        return;
    }
    span->len = 0;
    span->ptr = 0;
    if (mem->mErrorCallback != 0) {
        mem->mErrorCallback(mem->mErrorArg, -3);
    }
}

void CriBufCommitSpan(CriBuf *mem, int mode, CriSpan *span) {
    CriSjLockEnter();
    CriBufCommitSpanNoLock(mem, mode, span);
    CriSjLockLeave();
}

void CriBufCommitSpanNoLock(CriBuf *mem, int mode, CriSpan *span) {
    if (mem == 0) {
        CriBufSendJoinedText("E2004090243", " : NULL pointer is passed.");
        return;
    }
    if (mem->used == 0) {
        CriBufSendJoinedText("E2004090244", " : Specified handle is invalid.");
        return;
    }
    if (span->len <= 0) {
        return;
    }
    if (span->ptr == 0) {
        return;
    }
    if (!(mode != 0 && mode != 1)) {
        return;
    }
    span->len = 0;
    span->ptr = 0;
    if (mem->mErrorCallback != 0) {
        mem->mErrorCallback(mem->mErrorArg, -3);
    }
}

void CriBufPutBackSpan(CriBuf *mem, int mode, CriSpan *span) {
    CriSjLockEnter();
    CriBufPutBackSpanNoLock(mem, mode, span);
    CriSjLockLeave();
}

void CriBufPutBackSpanNoLock(CriBuf *mem, int mode, CriSpan *span) {
    int pos;
    if (mem == 0) {
        CriBufSendJoinedText("E2004090245", " : NULL pointer is passed.");
        return;
    }
    if (mem->used == 0) {
        CriBufSendJoinedText("E2004090246", " : Specified handle is invalid.");
        return;
    }
    if (span->len <= 0) {
        return;
    }
    if (span->ptr == 0) {
        return;
    }
    if (mode == 0) {
        if (mem->mErrorCallback != 0) {
            mem->mErrorCallback(mem->mErrorArg, -3);
        }
        return;
    }
    if (mode == 1) {
        pos = mem->mReadPos - span->len;
        if (pos <= 0) {
            pos = 0;
        }
        mem->mReadPos = pos;
        mem->mDataBytes = mem->size < mem->mDataBytes + span->len ? mem->size : mem->mDataBytes + span->len;
        if (pos != (int) span->ptr - (int) mem->buf && mem->mErrorCallback != 0) {
            mem->mErrorCallback(mem->mErrorArg, -3);
        }
        return;
    }
    span->len = 0;
    span->ptr = 0;
    if (mem->mErrorCallback != 0) {
        mem->mErrorCallback(mem->mErrorArg, -3);
    }
}

/* *out = the count available for mode, at most max; returns TRUE when that is max. */
int CriBufCanGet(CriBuf *mem, int mode, int max, int *out) {
    int full;
    CriSjLockEnter();
    full = CriBufCanGetNoLock(mem, mode, max, out);
    CriSjLockLeave();
    return full;
}

int CriBufCanGetNoLock(CriBuf *mem, int mode, int max, int *out) {
    int count;
    if (mem == 0) {
        CriBufSendJoinedText("E2004090247", " : NULL pointer is passed.");
        return 0;
    }
    if (mem->used == 0) {
        CriBufSendJoinedText("E2004090248", " : Specified handle is invalid.");
        return 0;
    }
    if (mode == 0) {
        count = 0;
    } else if (mode == 1) {
        count = mem->mDataBytes;
        if (count >= max) {
            count = max;
        }
    } else {
        count = 0;
        if (mem->mErrorCallback != 0) {
            mem->mErrorCallback(mem->mErrorArg, -3);
        }
    }
    *out = count;
    return count == max;
}

void CriSjLockAddRef(void) {
    gLock.cnt++;
    if (gLock.cnt == 1) {
        gLock.f4 = 0;
    }
}

void CriSjLockReleaseRef(void) {
    gLock.cnt--;
    if (gLock.cnt == 0) {
        gLock.f4 = 0;
    }
}

void CriSjLockEnter(void) {
    CriLockEnter1();
}

void CriSjLockLeave(void) {
    CriLockLeave1();
}

void CriPool3AddRef(void) {
    CriSjLockAddRef();
    CriSjLockEnter();
    CriPool3AddRefNoLock();
    CriSjLockLeave();
}
