/* CRI stream control */
#include "cri_sj.h"
#include "cri_stm.h"
#include "cri_stm_ctl.h"
#include "cri_dev.h"
#include "cri_err.h"
#include "cri_adx_err.h"
#include "cri_adx_buf.h"

extern int data_022163dc;
Stm data_022163f0[10];
StmGlob data_022163d8;

extern void func_02041f84(void);
extern void StmAdvance(Stm *);
extern void StmAdvanceRead(Stm *);
extern int func_0204273c(void *);
extern int func_02042714(Stm *, int, int);
extern void StmAdvanceAllInner(void);
extern void func_020426d0(void);

static void StmSetReadEndInner(Stm *s, int v);

void StmSetReadEnd(Stm *s, int v) {
    func_02042748();
    StmSetReadEndInner(s, v);
    func_02042754();
}

static void StmSetReadEndInner(Stm *s, int v) {
    if (v < 0) {
        v = s->sectors;
    }
    s->i34 = v;
}

void func_02041f84(void) {
    data_022163d8.i14++;
}

static inline int tail(Stm *s) {
    int cfg = data_022163d8.i10;
    if (cfg >= 0 && s->i50 >= cfg) {
        s->state = 4;
        return 1;
    }
    if (s->i50 < 0x7fffffff) {
        s->i50++;
    }
    return 0;
}

void StmAdvanceRead(Stm *s) {
    void *h = s->h8;
    CriVObj *io = s->io;
    int st = CriDevGetState(h);
    StmLockEnter();
    if (s->s2 == 1) {
        if (st == 1) {
            int n;
            int sec;
            CriSpan a;
            CriSpan c;
            CriSpan b;
            s->s2 = 0;
            StmLockLeave();
            n = s->i24;
            CriSplitSpan(&s->span, n << 11, &c, &b);
            io->vt->commit(io, 1, &c);
            io->vt->put(io, 0, &b);
            s->i5c += s->i24;
            s->i38 += n << 11;
            s->span.ptr = 0;
            s->span.len = 0;
            sec = s->sectors;
            if (s->i5c == s->i34 && s->cb) {
                s->cb(s->cbarg);
            }
            if (s->i5c >= sec) {
                s->state = 3;
            } else if (!(s->i60 > (unsigned) s->i38 >> 11)) {
                if (s->i60 < 0xfffff) {
                    s->state = 3;
                }
            }
            s->i50 = 0;
        } else if (st == 3) {
            s->s2 = 0;
            StmLockLeave();
            io->vt->put(io, 0, &s->span);
            s->span.ptr = 0;
            s->span.len = 0;
            if (func_020470e0(s->h8) == 0) {
                s->state = 4;
            } else {
                tail(s);
            }
        } else {
            StmLockLeave();
        }
    } else {
        StmLockLeave();
    }
    if (s->state == 4) {
        return;
    }
    StmLockEnter();
    if (s->s2 == 0) {
        s->s2 = 1;
        s->span.ptr = 0;
        s->span.len = 0;
        StmLockLeave();
        if (s->b48 == 1 || s->b4c == 1) {
            s->s2 = 0;
            return;
        }
        if (s->sectors == 0) {
            s->s2 = 0;
            s->i24 = 0;
            s->state = 3;
            return;
        }
        if (io == 0 || io->vt == 0) {
            s->s2 = 0;
            func_02041f84();
            return;
        }
        {
            int r = io->vt->size(io, 0);
            int n;
            CriSpan a;
            if (s->i44 - r >= s->i20) {
                s->s2 = 0;
                return;
            }
            io->vt->get(io, 0, s->i1c, &a);
            n = a.len / 2048;
            if (s->i34 - s->i5c <= n) {
                n = s->i34 - s->i5c;
            }
            if (n >= s->sectors - s->i5c) {
                n = s->sectors - s->i5c;
            }
            if (n >= s->i30) {
                n = s->i30;
            }
            CriDevSetPos(s->h8, s->c + s->i5c, 0);
            if (s->i60 != 0xfffff) {
                int x = s->i60 - s->i38 / 2048;
                if (n >= x) {
                    n = x;
                }
            }
            s->i24 = CriDevRead(s->h8, n, a.ptr);
            s->span.ptr = a.ptr;
            s->span.len = a.len;
            if (s->i24 > 0) {
                return;
            }
            io->vt->put(io, 0, &s->span);
            s->span.ptr = 0;
            s->span.len = 0;
            s->s2 = 0;
            if (CriDevGetState(s->h8) != 3) {
                return;
            }
            if (func_020470e0(s->h8) == 0) {
                s->state = 4;
                return;
            }
            tail(s);
        }
    } else {
        StmLockLeave();
    }
}

void StmAdvance(Stm *s) {
    if (s->s2 == 0) {
        if (s->b4c == 1) {
            s->b4c = 0;
            if (s->b4b == 0) {
                s->state = 1;
            }
        }
        if (s->b4a == 1) {
            if (s->h8) {
                void *h = s->h8;
                s->h8 = 0;
                CriDevDeallocHandle(h);
            }
            StmLockEnter();
            s->b4a = 0;
            s->b4d = 0;
            StmLockLeave();
        }
        {
            int fl;
            StmLockEnter();
            fl = 0;
            if (s->b49 == 1) {
                if (s->b49 == 1 && s->b4a == 1) {
                    return;
                }
                if (s->b4d == 0) {
                    s->b4d = 1;
                    StmLockLeave();
                    fl = 1;
                    if (s->h8 == 0) {
                        s->h8 = CriDevAllocHandle(s->i54, s->i58, 0);
                        if (s->h8 == 0) {
                            SendErrConcat("E02110501 adxstmf_stat_exec: can't open ", s->i54);
                            s->state = 4;
                            s->b4d = 0;
                            s->b49 = 0;
                            return;
                        }
                    }
                }
                if (s->b4d == 1) {
                    long long x;
                    int nsec;
                    if (fl == 0) {
                        StmLockLeave();
                    }
                    if (s->b49 == 1 && s->b4a == 1) {
                        return;
                    }
                    if (s->i58 == 0) {
                        x = CriDevGetSize(s->h8);
                        if (x < 0) {
                            x = CriDevGetSizeByPath(s->i54);
                        }
                        nsec = (x + 0x7ff) / 0x800;
                    } else {
                        CriDevSetPos(s->h8, 0, 2);
                        nsec = CriDevGetPos(s->h8);
                        x = nsec << 11;
                        CriDevSetPos(s->h8, 0, 0);
                    }
                    if (s->size == 0x7ffff800LL) {
                        s->size = x;
                        s->sectors = nsec;
                    }
                    if (s->c > nsec) {
                        s->c = nsec;
                    }
                    if (s->sectors + s->c > nsec) {
                        int d = nsec - s->c;
                        s->sectors = d;
                        s->size = (long long) d << 11;
                    }
                    StmSetPos(s, 0);
                    s->b49 = 0;
                    if (CriDevGetState(s->h8) == 3) {
                        SendErrConcat("E05072801 adxstmf_stat_exec: can't open ", s->i54);
                        if (s->h8) {
                            void *h = s->h8;
                            s->h8 = 0;
                            CriDevDeallocHandle(h);
                        }
                        s->state = 4;
                        s->b4d = 0;
                        s->b49 = 0;
                        return;
                    }
                }
            } else {
                StmLockLeave();
            }
        }
        if (s->b4b == 1) {
            s->b4b = 0;
        }
    }
    if (s->state == 2 && s->b4d == 1 && s->b49 == 0) {
        StmAdvanceRead(s);
    }
}

void StmAdvanceAll(void) {
    func_02042748();
    StmAdvanceAllInner();
    func_02042754();
}

void StmAdvanceAllInner(void) {
    int i;
    Stm *p;
    if (func_0204273c(&data_022163dc) == 0) {
        return;
    }
    p = data_022163f0;
    for (i = 0; i < 10; i++, p++) {
        if (p->used == 1) {
            StmAdvance(p);
        }
    }
    data_022163d8.idxB = 0;
}

void func_020426bc(void) {
    func_02042748();
    func_020426d0();
    func_02042754();
}

void func_020426d0(void) {
    CriDevAdvanceAll();
}
void func_020426dc(void) {}

int func_020426e0(Stm *s, int a, int b) {
    int r;
    func_02042748();
    r = func_02042714(s, a, b);
    func_02042754();
    return r;
}

int func_02042714(Stm *s, int a, int b) {
    s->i20 = a;
    s->i1c = b;
    return 1;
}

/* The shared CRI lock: func_0203eda4 / func_0203edb0 are CriLockEnter1 / CriLockLeave1 (cri_adx_buf.c). */
void StmLockEnter(void) {
    func_0203eda4();
}
void StmLockLeave(void) {
    func_0203edb0();
}
int func_0204273c(void *p) {
    return CriTrySetFlag(p);
}
void func_02042748(void) {
    func_0203edbc();
}
void func_02042754(void) {
    func_0203edc0();
}
