#include "cri_obj_b.h"
#include "cri_adx_buf.h"
#include "cri_slot.h"
#include "cri_adx_hooks.h"
#include "cri_state.h"
#include "cri_err.h"

extern void CopyShorts(short *, short *, int);
extern void func_0203e9dc(CriObj *);

void func_0203e954(CriObj *o, int n) {
    CriSlot *h = o->mSlot;
    short *p = o->mJobPcm;
    p += o->mWritePos;
    CriSlotSetupMode1(h, o->mInput, n, p, 0);
    CriSlotStart(h);
}

void func_0203e994(CriObj *o, int n) {
    short *p = o->mJobPcm + o->mWritePos;
    CriSlot *h = o->mSlot;
    CriSlotSetupMode2(h, o->mInput, n * 2, p, p + o->mJobPcmStride);
    CriSlotStart(h);
}

void func_0203e9dc(CriObj *o) {
    int pos, lim, f, x, u, r5, y, base, t, a, b, yb;
    f = o->mJobChannels;
    a = o->mInputBlocks / f;
    pos = o->mSamplesRemaining;
    b = o->mJobBlockSamples;
    t = pos + b - 1;
    base = o->mWritePos;
    r5 = o->mWriteSpace;
    x = t / b;
    u = b - 1 - (t % b);
    lim = o->mJobPcmSamples;
    y = (lim - base + b - 1) / b;
    yb = y * b;
    if (x < y) {
        if (base + yb - u < lim) {
            y++;
        }
    }
    if (pos < r5) {
        r5 += u;
    }
    r5 = r5 / b;
    if (a > r5) {
        a = r5;
    }
    if (a > x) {
        a = x;
    }
    if (a > y) {
        a = y;
    }
    if (f == 2) {
        func_0203e994(o, a);
    } else {
        func_0203e954(o, a);
    }
}

void CopyShorts(short *dst, short *src, int n) {
    while (n > 0) {
        *dst++ = *src++;
        n--;
    }
}

void func_0203eb00(short *base, int a, int b, int n) {
    CopyShorts(base, base + a, n);
    CopyShorts(base + b, base + (b + a), n);
}

void func_0203eb38(short *base, int a, int b, int n) {
    CopyShorts(base, base + a, n);
}

extern void func_0203eb38(short *, int, int, int);
extern void func_0203eb00(short *, int, int, int);

void func_0203eb4c(CriObj *o) {
    int c = o->mJobBlockSize;
    int b = o->mJobBlockSamples;
    int base = o->mWritePos;
    short *buf = o->mJobPcm;
    int lim = o->mPcmBufSamples;
    int gap = o->mPcmStride;
    int v, f, q, r, n, d;
    int t = o->mSamplesRemaining + b - 1;
    int rem = b - 1 - (t % b);
    v = CriSlotGetResult(o->mSlot);
    f = o->mJobChannels;
    q = (v * b) / f;
    r = t / b;
    if (r * f <= v) {
        q -= rem;
    }
    n = base + q;
    o->mDecodedSamples = q;
    o->mDecodedBytes = v * c;
    if (n < lim) {
        return;
    }
    d = n - lim;
    if (o->mJobChannels == 2) {
        func_0203eb00(buf, lim, gap, d);
    } else {
        func_0203eb38(buf, lim, gap, d);
    }
}

void func_0203ec2c(CriObj *o) {
    if (o->state == 1 && CriSlotGetState(o->mSlot) == 0) {
        o->mPrepareCallback(o->mPrepareArg, &o->mWritePos, &o->mWriteSpace, &o->mSamplesRemaining);
        func_0203e9dc(o);
        o->state = 2;
    }
    if (o->state != 2) {
        return;
    }
    CriSlotRun(o->mSlot);
    if (CriSlotGetState(o->mSlot) != 3) {
        return;
    }
    func_0203eb4c(o);
    func_020448fc(o->mSlot);
    o->mDoneCallback(o->mDoneArg, o->mDecodedBytes, o->mDecodedSamples);
    o->state = 3;
}

extern void func_0203ed0c(CriObj *);

void CriObjAdvance(CriObj *o) {
    int m = o->mFormat;
    if (m == 0) {
        func_0203ec2c(o);
    } else if (m == 10) {
        func_0203deac(o);
    }
    if (o->mProgressCallback != 0) {
        func_0203ed0c(o);
    }
}

void func_0203ed0c(CriObj *o) {
    int c = o->mDecodedSamples;
    int d = o->mDecodedBytes - o->mReportedBytes;
    if (d < 0) {
        d = 0x7fffffff - o->mReportedBytes + o->mDecodedBytes;
    }
    o->mProgressCallback(o->mProgressArg, d, o->mChannelCount * (c << 1));
    o->mReportedBytes = o->mDecodedBytes;
}

volatile CriLock data_02215c6c;

void func_0203ed54(void) {
    data_02215c6c.cnt++;
    if (data_02215c6c.cnt == 1) {
        data_02215c6c.f4 = 0;
    }
}

void func_0203ed7c(void) {
    data_02215c6c.cnt--;
    if (data_02215c6c.cnt == 0) {
        data_02215c6c.f4 = 0;
    }
}

void func_0203eda4(void) {
    CriLockEnter1();
}

void func_0203edb0(void) {
    CriLockLeave1();
}

/* Empty in this build: the outer API functions (AdxAlloc, AdxGetState, ..., func_02042748 / func_02042754)
   bracket their inner calls with func_0203edbc / func_0203edc0. */
void func_0203edbc(void) {}

void func_0203edc0(void) {}
