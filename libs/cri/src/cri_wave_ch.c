/* CRI sound channel objects */
#include "cri_state.h"
#include "cri_sj.h"
#include "cri_wave_ch.h"
#include "cri_file.h"
#include "cri_err.h"
#include "cri_snd_out.h"
#include "cri_file_obj.h"
#include "cri_misc_tail.h"

ChGlob data_02218450;
int data_0221844c;
extern void *data_020ae094;
const char data_0209e3d4[] = "\nNITRORNA/NITRO Ver.1.03 Build:Apr 28 2008 14:12:44\n\0Append: MW4020\n";

extern void CopyBytes(void *, void *, int);

extern void func_02048940(Ch *);

int func_020487e8(Ch *c);
int ChIsSndOutStarted(Ch *c);
void func_02048940(Ch *c);
void ChClearSpace(Ch *c);
void ChAdvance(Ch *c);

void func_02048304(void) {
    data_020ae094 = (void *) data_0209e3d4;
    if (data_0221844c == 0) {
        func_020491d0();
        __clear(&data_02218450, sizeof(ChGlob));
        func_02049a58();
        data_02218450.n = 2;
        data_02218450.ids[0] = 4;
        data_02218450.ids[1] = 5;
    }
    data_0221844c++;
}

void func_02048398(void) {
    int i;
    if (--data_0221844c != 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (data_02218450.ch[i].used == 1) {
            ChDealloc(&data_02218450.ch[i]);
        }
    }
    func_02049aac();
    func_02049200();
}

void ChSetChannelIds(void *p, int n) {
    if (n > 8) {
        return;
    }
    data_02218450.n = n;
    if (n <= 0) {
        return;
    }
    if (p == 0) {
        return;
    }
    CopyBytes(data_02218450.ids, p, n);
}

Ch *ChAlloc(CriVObj **srcs, int n, char *a2) {
    Ch *c;
    int i, j;
    unsigned char id;
    SndOut *p;
    if (n <= 0) {
        return 0;
    }
    if (srcs == 0) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        if (srcs[i] == 0) {
            return 0;
        }
    }
    for (i = 0; i < 4; i++) {
        if (data_02218450.ch[i].used == 0) {
            break;
        }
    }
    if (i == 4) {
        CriMsgSendText("E04051004:Not enough RNA handle.\n");
        return 0;
    }
    c = &data_02218450.ch[i];
    c->ncnt = n;
    c->nch = c->ncnt;
    for (i = 0; i < c->nch; i++) {
        c->src[i] = srcs[i];
    }
    c->s18 = 0;
    for (j = 0; j < n; j++) {
        id = 0xff;
        if (data_02218450.cb != 0) {
            data_02218450.cb(&id);
        } else {
            for (i = 0; i < data_02218450.n; i++) {
                if (data_02218450.use[i] == 0) {
                    data_02218450.use[i] = 1;
                    id = data_02218450.ids[i];
                    break;
                }
            }
        }
        if (id == 0xff) {
            ChDealloc(c);
            return 0;
        }
        p = func_02049b20(j, a2, id);
        if (p == 0) {
            ChDealloc(c);
            return 0;
        }
        c->pl[j] = p;
    }
    func_02048f2c(c, c->ncnt);
    func_02048f38(c, 0x7fd8);
    func_02049118(c, 0x10);
    ChSetVolume(c, 0);
    if (c->nch == 2) {
        func_02049088(c, 0, -15);
        func_02049088(c, 1, 15);
    } else {
        func_02049088(c, 0, 0);
    }
    c->flags = 0;
    c->used = 1;
    c->b4 = 0;
    c->b5 = 0;
    c->b6 = 0;
    c->b7 = 0;
    return c;
}

void ChDealloc(Ch *c) {
    int i, j;
    if (c == 0) {
        return;
    }
    ChSetSndOutStarted(c, 0);
    func_0204871c(c, 0);
    for (i = 0; i < c->nch; i++) {
        for (j = 0; j < data_02218450.n; j++) {
            if (data_02218450.ids[j] == c->pl[i]->id) {
                data_02218450.use[j] = 0;
                break;
            }
        }
        func_02049c04(c->pl[i]);
    }
    c->used = 0;
}

void func_02048718(Ch *a) {}

static inline int nplay(Ch *c) {
    int n;
    if (c->b4 >= 1 && c->ncnt == 1 && c->nch == 2) {
        n = 2;
    } else {
        n = c->ncnt;
    }
    return n;
}

void func_0204871c(Ch *c, int m) {
    int n, i;
    if (c == 0) {
        return;
    }
    if (m == func_020487e8(c)) {
        return;
    }
    if (m == 1) {
        func_020482e0();
        n = nplay(c);
        for (i = 0; i < n; i++) {
            SndOutStop(c->pl[i]);
            c->pl[i]->i14 = 0;
            SndOutSetup(c->pl[i]);
        }
        c->b6 = 2;
        c->flags |= 1;
        func_020482ec();
        c->s2e = 0;
        c->s30 = 0;
        c->s2c = 0;
    } else if (m == 0) {
        c->flags ^= 1;
    }
}

int func_020487e8(Ch *c) {
    int r;
    if (c == 0) {
        return -1;
    }
    if (c->flags & 1) {
        r = 1;
    } else {
        r = 0;
    }
    return r;
}

void ChSetSndOutStarted(Ch *c, int m) {
    int n, i;
    if (c == 0) {
        return;
    }
    if (m == ChIsSndOutStarted(c)) {
        return;
    }
    n = nplay(c);
    if (m == 1) {
        if ((c->flags & 8) == 8) {
            return;
        }
        for (i = 0; i < n; i++) {
            SndOutStart(c->pl[i]);
        }
        c->flags = (c->flags | 2) & ~4;
    } else if (m == 0) {
        for (i = 0; i < n; i++) {
            SndOutStop(c->pl[i]);
        }
        c->flags ^= 2;
    }
}

int ChIsSndOutStarted(Ch *c) {
    int r;
    if (c == 0) {
        return -1;
    }
    if (c->flags & 2) {
        r = 1;
    } else {
        r = 0;
    }
    return r;
}

int ChGetFilledSamples(Ch *c) {
    if (c == 0) {
        return -1;
    }
    return SndOutGetFilledSamples(c->pl[0]);
}

int ChGetSpaceSamples(Ch *c) {
    if (c == 0) {
        return -1;
    }
    return SndOutGetSpaceSamples(c->pl[0]);
}

int func_02048930(Ch *c) {
    if (c == 0) {
        return -1;
    }
    return c->b6;
}

void func_02048940(Ch *c) {
    unsigned short so;
    unsigned short k;
    int r4;
    short *r5;
    CriSpan sp[2];
    unsigned t7;
    unsigned short s2;
    unsigned short s0;
    int r7;
    int r6;
    long r8;
    int zero;
    CriSpan tm[2];
    if (c->ncnt == 1) {
        if (c->s2c >= 6) {
            sp[0].ptr = 0;
            r4 = c->s2c;
            r5 = c->buf + c->s2e;
        } else {
            r6 = c->src[0]->vt->size(c->src[0], 1);
            if (r6 > 0 || r6 > 0) {
                c->src[0]->vt->get(c->src[0], 1, r6, &sp[0]);
                r5 = sp[0].ptr;
                r4 = sp[0].len;
                if (c->b5 != 0) {
                    if (r6 >= c->s32 * 2) {
                        r8 = c->s32;
                        if (r4 >= c->s32 * 2) {
                            r7 = (unsigned short) (c->s32 * 2);
                        } else {
                            CopyBytes(data_02218450.tmp, r5, r4);
                            c->src[0]->vt->commit(c->src[0], 0, &sp[0]);
                            r7 = (unsigned short) (r8 * 2 - r4);
                            c->src[0]->vt->get(c->src[0], 1, r7, &sp[0]);
                            CopyBytes(data_02218450.tmp + r4 / 2, sp[0].ptr, sp[0].len);
                            r4 = sp[0].len;
                            r5 = data_02218450.tmp;
                        }
                    } else if (c->flags & 4) {
                        r8 = r4 / 2;
                        r7 = (unsigned short) r4;
                    } else {
                        r5 = 0;
                        r4 = 0;
                        r7 = 0;
                    }
                    if (r4 != 0) {
                        r6 = (r8 * c->b5 / 100) & ~3;
                        r4 = r6 * 2;
                        CriCrossFadeResizeSamples(r5, r8, c->buf + c->s30, r6);
                        c->s30 += r6;
                        r5 = c->buf + c->s2e;
                        c->s2c += (unsigned short) r4;
                    }
                }
            } else {
                r4 = c->s2c;
                if (r4 == 0) {
                    return;
                }
                r5 = c->buf + c->s2e;
                sp[0].ptr = 0;
            }
        }
        if (c->nch == 2 && c->b4 >= 1) {
            r6 = func_0204a05c(c->pl[0], r4, &s2);
            t7 = func_0204a05c(c->pl[1], r4, &s0);
            if ((unsigned) r6 > t7) {
                r6 = t7;
                so = s0;
            } else {
                so = s2;
            }
            if (so != 0 && c->b4 != 2) {
                func_0204a244(c->pl[0], r5, so);
                func_0204a244(c->pl[1], r5, so);
            }
        } else {
            r6 = func_0204a05c(c->pl[0], r4, &so);
            if (so != 0) {
                func_0204a244(c->pl[0], r5, so);
            }
        }
        if (c->b5 != 0) {
            if (c->s2c != 0) {
                c->s2e += (unsigned) r6 >> 1;
                c->s2c -= r6;
                if (c->s2c < 6) {
                    if (c->s2c != 0) {
                        CopyBytes(c->buf, c->buf + c->s2e, c->s2c);
                    }
                    c->s30 = (unsigned) c->s2c >> 1;
                    c->s2e = 0;
                }
            }
        } else {
            r7 = r6;
        }
    } else {
        int a = c->src[0]->vt->size(c->src[0], 1);
        int b = c->src[1]->vt->size(c->src[1], 1);
        c->src[0]->vt->get(c->src[0], 1, a, &sp[0]);
        c->src[1]->vt->get(c->src[1], 1, b, &sp[1]);
        r4 = func_0204a05c(c->pl[0], sp[0].len, &s2);
        r7 = func_0204a05c(c->pl[1], sp[1].len, &s0);
        if ((unsigned) r4 > (unsigned) r7) {
            so = s0;
        } else {
            r7 = r4;
            so = s2;
        }
        if (so != 0) {
            func_0204a244(c->pl[0], sp[0].ptr, so);
            func_0204a244(c->pl[1], sp[1].ptr, so);
        }
    }
    if (sp[0].ptr == 0) {
        return;
    }
    zero = 0;
    for (k = zero; c->ncnt > k; k++) {
        if (r7 == sp[k].len) {
            c->src[k]->vt->commit(c->src[k], zero, &sp[k]);
        } else if (r7 == 0) {
            c->src[k]->vt->put(c->src[k], 1, &sp[k]);
        } else {
            CriSplitSpan(&sp[k], r7, &sp[k], &tm[k]);
            c->src[k]->vt->commit(c->src[k], zero, &sp[k]);
            c->src[k]->vt->put(c->src[k], 1, &tm[k]);
        }
    }
}

void ChClearSpace(Ch *c) {
    int n, i;
    n = nplay(c);
    for (i = 0; i < n; i++) {
        SndOutClearSpace(c->pl[i]);
    }
}

void ChAdvance(Ch *c) {
    if (func_020487e8(c) == 1) {
        func_02048940(c);
        return;
    }
    if (ChIsSndOutStarted(c) != 1) {
        return;
    }
    if (c->s2c != 0) {
        func_02048940(c);
    } else {
        ChClearSpace(c);
    }
    if (SndOutGetFilledSamples(c->pl[0]) != 0) {
        return;
    }
    c->b6 = 0;
    ChSetSndOutStarted(c, 0);
}

void ChAdvanceAll(void) {
    int i;
    for (i = 0; i < 4; i++) {
        if (data_02218450.ch[i].used == 1) {
            ChAdvance(&data_02218450.ch[i]);
        }
    }
}

void func_02048f2c(Ch *c, int v) {
    if (c != 0) {
        c->ncnt = v;
    }
}

void func_02048f38(Ch *c, int rate) {
    int i;
    if (c == 0) {
        return;
    }
    if (func_02049b18(c->pl[0]) == 0) {
        c->b7 = 0;
    } else if (rate == 0x7fd8) {
        c->b7 = 0;
    } else if (rate == 0x7fd8 / 8 || rate == 0x7fd8 / 4 || rate == 0x7fd8 / 2 || rate == 0x2ff1 || rate == 0x2ff1 * 2 ||
               rate == 0x4fe7) {
        c->b7 = rate / 4091;
    } else if (rate == 0x553a) {
        c->b7 = 9;
    } else {
        c->b7 = 0;
        CriMsgSendText("E06110200:Inaccurate frequency.\n");
    }
    for (i = 0; i < c->nch; i++) {
        c->s0c = func_02049e08(c->pl[i], rate);
    }
}

void ChSetVolume(Ch *c, int v) {
    short x;
    int i;
    if (c == 0) {
        return;
    }
    if (v >= 0) {
        v = 0;
    }
    x = v;
    if (x <= -999) {
        x = -999;
    }
    c->s18 = x;
    for (i = 0; i < c->nch; i++) {
        SndOutSetVolume(c->pl[i], c->s18);
    }
}

void func_02049088(Ch *c, int idx, int v) {
    short t;
    if (c == 0) {
        return;
    }
    if (idx >= c->nch) {
        return;
    }
    if (v >= 15) {
        v = 15;
    }
    t = v;
    if (t <= -15) {
        t = -15;
    }
    c->s1a[idx] = t;
    if (c->b4 >= 1 && c->ncnt == 1 && c->nch == 2) {
        func_0204aab0(c->pl[0], -15);
        func_0204aab0(c->pl[1], 15);
    } else {
        func_0204aab0(c->pl[idx], c->s1a[idx]);
    }
}

void func_02049118(Ch *c, int v) {
    if (c != 0) {
        c->s0e = v;
    }
}

void func_02049124(Ch *c) {
    if (c != 0) {
        c->flags |= 4;
    }
}

int func_02049138(Ch *c) {
    return (c->flags & 8) == 8 ? 1 : 0;
}

#pragma explicit_zero_data on
void *data_020ae094 = 0;
#pragma explicit_zero_data reset
