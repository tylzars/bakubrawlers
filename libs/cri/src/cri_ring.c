/* CRI middleware */
#include "cri_sj.h"
#include "cri_ring.h"
#include "cri_misc_tail.h"
#include "cri_ring2.h"
extern void *memset(void *, int, int);

/* ---- 24-entry ring buffer pool (0x48 bytes) ---- */

typedef struct CriRingVt {
    void *unk00[3];
    void (*mDealloc)(CriRing *);
    int (*mGetUuid)(CriRing *);
    void (*mReset)(CriRing *);
    void (*mGetSpan)(CriRing *, int, int, CriSpan *);
    void (*mPutBackSpan)(CriRing *, int, CriSpan *);
    void (*mCommitSpan)(CriRing *, int, CriSpan *);
    int (*mGetSideBytes)(CriRing *, int);
    int (*mCanGet)(CriRing *, int, int, int *);
    void (*mSetCallback)(CriRing *, void (*)(void *, int), void *);
} CriRingVt;
void CriRingDealloc(CriRing *ring);
int CriRingGetUuid(CriRing *ring);
void CriRingReset(CriRing *ring);
void CriRingGetSpan(CriRing *ring, int mode, int max, CriSpan *span);
void CriRingCommitSpanWrapper(CriRing *, int, CriSpan *);
int CriRingGetSideBytes(CriRing *ring, int side);
void CriRingSetCallback(CriRing *ring, void (*callback)(void *, int), void *callbackArg);

CriRingVt gCriRingVt = {
    {0},
    CriRingDealloc,
    CriRingGetUuid,
    CriRingReset,
    CriRingGetSpan,
    CriRingPutBackSpan,
    CriRingCommitSpanWrapper,
    CriRingGetSideBytes,
    CriRingCanGet,
    CriRingSetCallback,
};

CriRing gRings[24];
int gRingCount;
const CriUuid gCriRingUuid = {0x3b9a9e81, 0x0dbb, 0x11d2, {0xa6, 0xbf, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};

extern void CriRingPoolAddRefNoLock(void);
extern void CriRingPoolReleaseRefNoLock(void);
extern CriRing *CriRingAllocNoLock(char *, int, int);
extern void CriRingDeallocNoLock(CriRing *);
extern int CriRingGetUuidNoLock(CriRing *);
extern void CriRingSetCallbackNoLock(CriRing *, void (*)(void *, int), void *);
extern void CriRingResetNoLock(CriRing *);
extern int CriRingGetSideBytesNoLock(CriRing *, int);
extern void CriRingGetSpanNoLock(CriRing *, int, int, CriSpan *);

void CriRingDefaultCallback(void) {
    CriSjSendText("SJRBF Error");
}

void CriRingSendJoinedText(const char *code, const char *msg) {
    char text[64];
    CriCopyString(text, 64, code);
    CriAppendString(text, 64, msg);
    CriSjSendText(text);
}

void CriRingPoolAddRef(void) {
    CriSjLockAddRef();
    CriSjLockEnter();
    CriRingPoolAddRefNoLock();
    CriSjLockLeave();
}

void CriRingPoolAddRefNoLock(void) {
    if (gRingCount == 0) {
        __clear(gRings, sizeof(gRings));
    }
    gRingCount++;
}

void CriRingPoolReleaseRef(void) {
    CriSjLockEnter();
    CriRingPoolReleaseRefNoLock();
    CriSjLockLeave();
    CriSjLockReleaseRef();
}

void CriRingPoolReleaseRefNoLock(void) {
    if (--gRingCount == 0) {
        __clear(gRings, sizeof(gRings));
    }
}

void *CriRingAlloc(char *buf, int size, int extra) {
    CriRing *ring;
    CriSjLockEnter();
    ring = CriRingAllocNoLock(buf, size, extra);
    CriSjLockLeave();
    return ring;
}

CriRing *CriRingAllocNoLock(char *buf, int size, int extra) {
    int i;
    CriRing *ring;
    for (i = 0; i < 24; i++) {
        if (gRings[i].used == 0) {
            break;
        }
    }
    if (i == 24) {
        ring = 0;
    } else {
        ring = &gRings[i];
        ring->used = 1;
        ring->vt = &gCriRingVt;
        ring->buf = buf;
        ring->size = size;
        ring->extra = extra;
        ring->mUuid = (void *) &gCriRingUuid;
        ring->mErrorCallback = (void (*)(void *, int)) CriRingDefaultCallback;
        ring->mErrorArg = ring;
        ring->mCommitCallback = 0;
        ring->mCommitArg = 0;
        CriRingResetNoLock(ring);
    }
    return ring;
}

void CriRingDealloc(CriRing *ring) {
    CriSjLockEnter();
    CriRingDeallocNoLock(ring);
    CriSjLockLeave();
}

void CriRingDeallocNoLock(CriRing *ring) {
    if (ring == 0) {
        CriRingSendJoinedText("E2004090201", " : NULL pointer is passed.");
        return;
    }
    if (ring->used == 0) {
        CriRingSendJoinedText("E2004090202", " : Specified handle is invalid.");
        return;
    }
    memset(ring, 0, 0x48);
    ring->used = 0;
}

int CriRingGetUuid(CriRing *ring) {
    int uuid;
    CriSjLockEnter();
    uuid = CriRingGetUuidNoLock(ring);
    CriSjLockLeave();
    return uuid;
}

int CriRingGetUuidNoLock(CriRing *ring) {
    if (ring == 0) {
        CriRingSendJoinedText("E2004090203", " : NULL pointer is passed.");
        return 0;
    }
    if (ring->used != 0) {
        return (int) ring->mUuid;
    }
    CriRingSendJoinedText("E2004090204", " : Specified handle is invalid.");
    return 0;
}

void CriRingSetCallback(CriRing *ring, void (*callback)(void *, int), void *callbackArg) {
    CriSjLockEnter();
    CriRingSetCallbackNoLock(ring, callback, callbackArg);
    CriSjLockLeave();
}

void CriRingSetCallbackNoLock(CriRing *ring, void (*callback)(void *, int), void *arg) {
    if (ring == 0) {
        CriRingSendJoinedText("E2004090205", " : NULL pointer is passed.");
        return;
    }
    if (ring->used != 0) {
        ring->mErrorCallback = callback;
        ring->mErrorArg = arg;
        return;
    }
    CriRingSendJoinedText("E2004090206", " : Specified handle is invalid.");
}

void CriRingReset(CriRing *ring) {
    CriSjLockEnter();
    CriRingResetNoLock(ring);
    CriSjLockLeave();
}

void CriRingResetNoLock(CriRing *ring) {
    if (ring == 0) {
        CriRingSendJoinedText("E2004090207", " : NULL pointer is passed.");
        return;
    }
    if (ring->used == 0) {
        CriRingSendJoinedText("E2004090208", " : Specified handle is invalid.");
        return;
    }
    ring->mDataBytes = 0;
    ring->mFreeBytes = ring->size;
    ring->mFreePos = 0;
    ring->mDataPos = 0;
    ring->mTotalFreeTaken = 0;
    ring->mTotalFreeCommitted = 0;
    ring->mTotalDataTaken = 0;
    ring->mTotalDataCommitted = 0;
}

int CriRingGetSideBytes(CriRing *ring, int side) {
    int bytes;
    CriSjLockEnter();
    bytes = CriRingGetSideBytesNoLock(ring, side);
    CriSjLockLeave();
    return bytes;
}

int CriRingGetSideBytesNoLock(CriRing *ring, int side) {
    if (ring == 0) {
        CriRingSendJoinedText("E2004090209", " : NULL pointer is passed.");
        return 0;
    }
    if (ring->used == 0) {
        CriRingSendJoinedText("E2004090210", " : Specified handle is invalid.");
        return 0;
    }
    if (side == 1) {
        return ring->mDataBytes;
    }
    if (side == 0) {
        return ring->mFreeBytes;
    }
    if (ring->mErrorCallback != 0) {
        ring->mErrorCallback(ring->mErrorArg, -3);
    }
    return 0;
}

void CriRingGetSpan(CriRing *ring, int mode, int max, CriSpan *span) {
    CriSjLockEnter();
    CriRingGetSpanNoLock(ring, mode, max, span);
    CriSjLockLeave();
}

void CriRingGetSpanNoLock(CriRing *ring, int mode, int max, CriSpan *span) {
    if (ring == 0) {
        CriRingSendJoinedText("E2004090211", " : NULL pointer is passed.");
        return;
    }
    if (ring->used == 0) {
        CriRingSendJoinedText("E2004090212", " : Specified handle is invalid.");
        return;
    }
    if (ring->size == 0) {
        CriRingSendJoinedText("E2004090219", " : Illegal buffer size.");
        return;
    }
    if (mode == 0) {
        int limit = ring->extra + (ring->size - ring->mFreePos);
        int len = ring->mFreeBytes;
        if (len >= limit) {
            len = limit;
        }
        span->len = len;
        if (len >= max) {
            len = max;
        }
        span->len = len;
        span->ptr = ring->buf + ring->mFreePos;
        ring->mFreePos = (ring->mFreePos + span->len) % ring->size;
        ring->mFreeBytes = ring->mFreeBytes - span->len;
        ring->mTotalFreeTaken = ring->mTotalFreeTaken + span->len;
    } else if (mode == 1) {
        int limit = ring->extra + (ring->size - ring->mDataPos);
        int len = ring->mDataBytes;
        if (len >= limit) {
            len = limit;
        }
        span->len = len;
        if (len >= max) {
            len = max;
        }
        span->len = len;
        span->ptr = ring->buf + ring->mDataPos;
        ring->mDataPos = (ring->mDataPos + span->len) % ring->size;
        ring->mDataBytes = ring->mDataBytes - span->len;
        ring->mTotalDataTaken = ring->mTotalDataTaken + span->len;
    } else {
        span->len = 0;
        span->ptr = 0;
        if (ring->mErrorCallback != 0) {
            ring->mErrorCallback(ring->mErrorArg, -3);
        }
    }
}

void CriRingCommitSpanWrapper(CriRing *ring, int mode, CriSpan *span) {
    CriRingCommitSpan(ring, mode, span);
}
