/* CRI stream player slots */
#include "cri_state.h"
#include "cri_sj.h"
#include "cri_obj_b.h"
#include "cri_stm_c.h"
#include "cri_ring2.h"
#include "cri_adx_player.h"
#include "cri_err.h"
#include "cri_adx_hooks.h"
#include "cri_adx_buf.h"
#include "cri_adx_err.h"
#include "cri_adx_hdr.h"
#include "cri_stm.h"
struct CriStm;

                      /* 0xb4 */

CriStm gCriStm[4];
CriStmSys gCriStmSys;
CriHook gCriHook;

extern char str_cri_a[], str_cri_b[];

extern void *memset(void *, int, int);
extern void *CopyBytes(void *, void *, int);
extern void CriStmAdvanceState1(CriStm *);
extern void func_02040d10(CriStm *);
extern void func_02041110(CriStm *);
extern void func_020412bc(CriStm *);
extern void CriStmAdvanceState2(CriStm *);
extern void func_020413f8(CriStm *);
extern void func_02041528(CriStm *);
extern void CriStmReset(CriStm *);
extern char data_020acaf4[], data_020acb14[], data_020acb38[], data_020acb5c[];

char data_020acaf4[] = "E03010901 ADXB_DecodeHeader: ";
char data_020acb14[] = "Can not decode this file format.";
char data_020acb38[] = "E07021901 adxsjd_decexec_start: ";
char data_020acb5c[] = "8 or 4bit WAV file can't playback continuously.";

void CriStmReset(CriStm *s) {
    s->ia0 = 0;
    s->i2c = 0;
    s->i30 = 0;
    s->i34 = 0;
    s->i38 = 0x7fffffff;
    s->i3c = -1;
    s->i40 = 0;
    s->i44 = 0;
    s->flag = 0;
    s->ia8 = 0;
    s->iac = 0;
}

int func_02040c40(void *arg, int *o0, int *o1, int *o2);

CriStm *CriStmAlloc(CriVObj *owner, int nch, CriVObj **srcs) {
    CriStm *s;
    int i, b, c;
    short *a;
    CriStm *p = gCriStm;
    CriVObj *first = srcs[0];
    for (i = 0; i < 4; i++) {
        if (p->used == 0) {
            break;
        }
        p++;
    }
    if (i == 4) {
        return 0;
    }
    s = &gCriStm[i];
    a = CriRingGetBuf(first);
    b = CriRingGetSize(first) / 2;
    c = b + CriRingGetExtra(first) / 2;
    s->obj = CriObjAlloc(nch, a, b, c);
    if (s->obj == 0) {
        return 0;
    }
    CriObjSetPrepareCallback(s->obj, func_02040c40, s);
    s->src = owner;
    s->nch = nch;
    for (i = 0; i < nch; i++) {
        s->ch[i] = srcs[i];
    }
    s->state = 0;
    CriStmReset(s);
    s->cb48 = 0;
    s->arg4c = 0;
    s->cb58 = 0;
    s->arg5c = 0;
    s->used = 1;
    return s;
}

void CriStmDealloc(CriStm *s) {
    if (s == 0) {
        return;
    }
    if (s->obj != 0) {
        void *o = s->obj;
        s->obj = 0;
        CriObjDealloc(o);
    }
    func_0203eda4();
    memset(s, 0, 0xb4);
    func_0203edb0();
}

int CriStmGetState(CriStm *s) {
    return s->state;
}

void CriStmSetSrc(CriStm *s, CriVObj *v) {
    s->src = v;
    func_0203de40(s->obj, v);
}

void func_02040964(CriStm *s, int v) {
    s->i38 = v;
    func_0203de64(s->obj, v);
}

void func_02040978(CriStm *s) {
    func_0203dec4(s->obj);
}

void CriStmStart(CriStm *s) {
    CriStmReset(s);
    s->state = 1;
}

void CriStmStop(CriStm *s) {
    StopCriObj(s->obj);
    s->state = 0;
}

void CriStmAdvanceState1(CriStm *s) {
    CriObj *obj;
    CriVObj *src;
    CriSpan a, b;
    int i, n, st;
    src = s->src;
    obj = s->obj;
    src->vt->get(src, 1, 0xc800, &a);
    i = 0;
    if (a.len > 0) {
        signed char *q = (signed char *) a.ptr;
        do {
            if (*q != 0) {
                break;
            }
            i++;
            q++;
        } while (i < a.len);
    }
    CriSplitSpan(&a, i, &b, &a);
    src->vt->commit(src, 0, &b);
    if (0x10 > a.len) {
        src->vt->put(src, 1, &a);
        return;
    }
    n = CriObjDecodeHeader(obj, a.ptr, a.len);
    if (n == 0 || n > a.len) {
        src->vt->put(src, 1, &a);
        return;
    }
    if (n < 0) {
        if (obj->mDefaultFormat != 0) {
            CriObjApplyDefaultFormat(obj);
            n = 0;
        } else {
            src->vt->put(src, 1, &a);
            if (CriObjGetIgnoreErrors() == 0) {
                SendErrConcat(data_020acaf4, data_020acb14);
            }
            s->state = 4;
            return;
        }
    }
    s->ia0 = n;
    if (s->i50 != 0) {
        int r10 = CriObjGetFormat(obj);
        int r9 = CriObjGetNumChannels(obj);
        int r8 = CriObjGetSampleRate(obj);
        int r0 = CriObjGetTotalSamples(obj);
        ((void (*)(int, int, int, int, int)) s->i50)(s->i54, r10, r9, r8, r0);
    }
    if (CriObjGetFormat(obj) == 4) {
        s->flag = 1;
    }
    if (CriObjGetFormat(obj) == 2) {
        int l = a.len;
        if (l >= 0x40) {
            l = 0x40;
        }
        CopyBytes(s->buf60, a.ptr, l);
    }
    st = CriObjGetFormat(obj);
    if (st == 10 || st == 11 || st == 12 || st == 20 || st == 15) {
        src->vt->put(src, 1, &a);
    } else {
        CriSplitSpan(&a, n, &a, &b);
        src->vt->commit(src, 0, &a);
        src->vt->put(src, 1, &b);
    }
    s->state = 2;
}

int func_02040c40(void *arg, int *o0, int *o1, int *o2) {
    CriStm *s = arg;
    CriVObj *first = s->ch[0];
    int i = 0;
    int h;
    if (CriObjGetNumChannels(s->obj) > 0) {
        CriSpan *q = s->chb;
        do {
            s->ch[i]->vt->get(s->ch[i], 0, 0x4000, q);
            i++;
            q++;
        } while (i < CriObjGetNumChannels(s->obj));
    }
    *o0 = ((int) s->chb[0].ptr - (int) CriRingGetBuf(first)) / 2;
    h = s->chb[0].len / 2;
    if (s->i38 <= h) {
        h = s->i38;
    }
    *o1 = h;
    if (s->i3c >= 0) {
        *o2 = s->i3c - s->i40;
    } else {
        *o2 = 0x1fffffff;
    }
    return CriObjGetPcmBuf(s->obj);
}

void func_02040d10(CriStm *s) {
    CriObj *obj;
    CriVObj *src;
    int flag, i, n, pos;
    short hdr;
    CriSpan t;
    CriSpan u;
    short sw;
    obj = s->obj;
    src = s->src;
    flag = 0;
    if (s->i3c >= 0 && s->i40 >= s->i3c) {
        if (s->cb48 != 0) {
            s->cb48(s->arg4c);
        }
    }
    if (s->flag == 1) {
        if (src->vt->size(src, 1) == 0) {
            s->state = 3;
            return;
        }
    }
    src->vt->get(src, 1, 0x7fffffff, &s->in);
    if (CriObjGetFormat(obj) == 0 && s->in.len >= 4) {
        short v = *(short *) s->in.ptr;
        sw = ((v >> 8) & 0xff) | ((v << 8) & 0xff00);
        if ((unsigned short) sw == 0x8001) {
            s->state = 3;
            if (func_0203f69c(s->in.ptr, s->in.len, &hdr) == 0) {
                if (hdr > s->in.len) {
                    src->vt->put(src, 1, &s->in);
                    return;
                }
                CriSplitSpan(&s->in, hdr, &s->in, &t);
                src->vt->commit(src, 0, &s->in);
                src->vt->put(src, 1, &t);
            }
            if (s->ia4 == 0) {
                return;
            }
            do {
                src->vt->get(src, 1, 0x7fffffff, &s->in);
                n = s->in.len;
                if (n == 0) {
                    return;
                }
                i = 0;
                if (n > 0) {
                    signed char *q = (signed char *) s->in.ptr;
                    do {
                        if (*q != 0) {
                            break;
                        }
                        i++;
                        q++;
                    } while (i < n);
                }
                CriSplitSpan(&s->in, i, &s->in, &t);
                src->vt->commit(src, 0, &s->in);
                src->vt->put(src, 1, &t);
            } while (i >= n);
            return;
        }
    }
    pos = func_02041744(s);
    if (s->i34 >= pos) {
        if (CriObjGetFormat(obj) == 1 && func_02041870(s) == 1) {
        } else {
            flag = 1;
        }
    } else {
        if (CriObjGetFormat(obj) == 10) {
            if (s->i34 + 0x240 >= pos) {
                flag = 1;
            }
        }
    }
    if (flag != 0) {
        s->state = 3;
        src->vt->put(src, 1, &s->in);
        return;
    }
    n = func_02041734(s);
    i = s->ch[0]->vt->size(s->ch[0], 0);
    if (n > i / 2) {
        src->vt->put(src, 1, &s->in);
        return;
    }
    if (func_02041870(s) != 1 && CriObjGetFormat(obj) == 1) {
        if (CriObjGetBitsPerSample(obj) == 16) {
            int nch = CriObjGetNumChannels(s->obj);
            int base = s->i34;
            int half = (int) (s->in.len / (nch)) / 2;
            if (base + half > pos) {
                CriSplitSpan(&s->in, nch * (pos - base) * 2, &s->in, &u);
                src->vt->put(src, 1, &u);
            }
        } else {
            SendErrConcat(data_020acb38, data_020acb5c);
        }
    }
    if (CriObjGetFormat(obj) == 10) {
        src->vt->put(src, 1, &s->in);
    }
    CriObjSetInput(obj, s->in.ptr, s->in.len);
    StartCriObj(obj);
}

void func_02041110(CriStm *s) {
    CriObj *obj = s->obj;
    CriVObj *src = s->src;
    int a, b, c, i;
    CriSpan x, y;
    a = CriObjGetTotalSamples(obj);
    b = CriObjGetDecodedBytes(obj);
    c = CriObjGetDecodedSamples(obj);
    if (CriObjGetFormat(obj) == 1 && func_02041870(s) == 1) {
    } else {
        int t = a - s->i34;
        c = c < t ? c : t;
    }
    CriSplitSpan(&s->in, b, &x, &y);
    src->vt->commit(src, 0, &x);
    src->vt->put(src, 1, &y);
    i = 0;
    if (CriObjGetNumChannels(s->obj) > 0) {
        CriSpan *q = s->chb;
        do {
            CriSplitSpan(q, c * 2, &x, &y);
            if (s->cb58 != 0) {
                s->cb58(s->arg5c, i, x.ptr, x.len);
            }
            s->ch[i]->vt->commit(s->ch[i], 1, &x);
            s->ch[i]->vt->put(s->ch[i], 0, &y);
            i++;
            q++;
        } while (i < CriObjGetNumChannels(s->obj));
    }
    s->i2c += c;
    s->i30 += b;
    s->i34 += c;
    s->i40 += c;
    s->i44 += b;
    CriObjClearDecodeDone(obj);
}

void func_020412bc(CriStm *s) {
    CriObj *obj = s->obj;
    int a = CriObjGetTotalSamples(obj);
    int b = CriObjGetDecodedBytes(obj);
    int c = CriObjGetDecodedSamples(obj);
    int t = a - s->i34;
    if (c >= t) {
        c = t;
    }
    s->i2c += c;
    s->i30 += b;
    s->i34 += c;
}

void CriStmAdvanceState2(CriStm *s) {
    CriObj *obj = s->obj;
    int st;
    if (CriObjGetState(obj) == 0) {
        func_02040d10(s);
    }
    CriObjAdvance(obj);
    if (CriObjGetState(obj) == 3) {
        func_02041110(s);
    }
    st = obj->mFormat;
    if (st == 10 || st == 20 || st == 11 || st == 12 || st == 15) {
        func_020412bc(s);
    }
}

void CriStmAdvance(CriStm *s) {
    if (s->ia8 > 0) {
        func_0203eda4();
        func_020413f8(s);
        func_0203edb0();
    }
    if (s->state == 2) {
        CriStmAdvanceState2(s);
    } else if (s->state == 1) {
        CriStmAdvanceState1(s);
    }
    if (s->iac > 0) {
        func_0203eda4();
        func_02041528(s);
        func_0203edb0();
    }
}

void func_020413f8(CriStm *s) {
    CriSpan p;
    int bytes = s->ia8 * 2;
    int i = 0;
    int half, len;
    if (s->nch > 0) {
        do {
            s->ch[i]->vt->get(s->ch[i], 0, 0x7fffffff, &p);
            bytes = bytes < p.len ? bytes : p.len;
            s->ch[i]->vt->put(s->ch[i], 0, &p);
            i++;
        } while (i < s->nch);
    }
    half = bytes / 2;
    len = half * 2;
    if (len <= 0) {
        return;
    }
    i = 0;
    if (s->nch > 0) {
        do {
            s->ch[i]->vt->get(s->ch[i], 0, len, &p);
            memset(p.ptr, 0, len);
            s->ch[i]->vt->commit(s->ch[i], 1, &p);
            i++;
        } while (i < s->nch);
    }
    s->ia8 -= half;
}

void func_02041528(CriStm *s) {
    CriSpan p;
    int bytes = s->iac * 2;
    int i = 0;
    int half, len;
    if (s->nch > 0) {
        do {
            s->ch[i]->vt->get(s->ch[i], 1, 0x7fffffff, &p);
            bytes = bytes < p.len ? bytes : p.len;
            s->ch[i]->vt->put(s->ch[i], 1, &p);
            i++;
        } while (i < s->nch);
    }
    half = bytes / 2;
    len = half * 2;
    if (len <= 0) {
        return;
    }
    i = 0;
    if (s->nch > 0) {
        do {
            s->ch[i]->vt->get(s->ch[i], 1, len, &p);
            s->ch[i]->vt->commit(s->ch[i], 0, &p);
            i++;
        } while (i < s->nch);
    }
    s->iac -= half;
}

void CriStmAdvanceAll(void) {
    int i;
    CriStm *p;
    if (gCriStmSys.pre != 0) {
        gCriStmSys.pre(gCriStmSys.preArg);
    }
    p = gCriStm;
    for (i = 0; i < 4; i++) {
        if (p->used == 1) {
            CriStmAdvance(p);
        }
        p++;
    }
    if (gCriStmSys.post != 0) {
        gCriStmSys.post(gCriStmSys.postArg);
    }
}

int func_020416b0(CriStm *s) {
    return s->i30;
}
int func_020416b8(CriStm *s) {
    return s->i2c;
}
void func_020416c0(CriStm *s, int v) {
    s->i34 = v;
}
void func_020416c8(CriStm *s, int v) {
    s->ia4 = v;
}
void CriStmSetEndCallback(CriStm *s, void (*cb)(void *), void *arg) {
    s->cb48 = cb;
    s->arg4c = arg;
}
void CriStmSetEnd(CriStm *s, int v) {
    s->i3c = v;
}
void func_020416e4(CriStm *s, int v) {
    s->i40 = v;
}
void func_020416ec(CriStm *s, int v) {
    s->i44 = v;
}
int func_020416f4(CriStm *s) {
    return CriObjGetFormat(s->obj);
}
int func_02041704(CriStm *s) {
    return CriObjGetSampleRate(s->obj);
}
int func_02041714(CriStm *s) {
    return CriObjGetNumChannels(s->obj);
}
int func_02041724(CriStm *s) {
    return CriObjGetOutputBits(s->obj);
}
int func_02041734(CriStm *s) {
    return CriObjGetBlockSamples(s->obj);
}
