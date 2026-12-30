#ifndef CRI_FADE_GRP_H
#define CRI_FADE_GRP_H

typedef struct CriFader CriFader;
typedef struct CriFx CriFx;
typedef struct CriFadeGrp CriFadeGrp;
typedef void (*CriGrpCb)(CriFadeGrp *, int);

typedef struct CriFxVt {
    int p0, p4;
    void (*m08)(CriFx *, int);
    void (*m0c)(CriFx *, int, int, int);
    void (*m10)(CriFx *, int, int);
    void (*m14)(CriFx *, int, int);
    void (*m18)(CriFx *, int, int);
    void (*m1c)(CriFx *);
    void (*m20)(CriFx *, int);
    int p24;
    int (*m28)(CriFx *);
    void (*m2c)(CriFx *, int);
    int p30;
    void (*m34)(CriFx *, int, int);
    int p38, p3c;
    int (*m40)(CriFx *);
} CriFxVt;

struct CriFx {
    CriFxVt *vt;
};

typedef struct CriFadeSlot {
    CriFx *obj;                       /* 0x00 */
    signed char st;                   /* 0x04 */
    signed char mode;                 /* 0x05 */
    short pad6;
    CriFader *f;                      /* 0x08 */
} CriFadeSlot;

struct CriFadeGrp {
    CriFx *objs[2];                   /* 0x00 */
    CriFx *cur;                       /* 0x08 */
    CriFx *prev;                      /* 0x0c */
    int i10, i14;
    CriFadeSlot slot[2];                  /* 0x18 */
    int w30[10];                      /* 0x30 */
    int w58, w5c, w60, w64, w68, w6c, w70, w74, w78, w7c;
    int w80[3];                       /* 0x80 */
    int ch_n;                         /* 0x8c */
    int w90[3];
    int w9c;                          /* 0x9c */
    int wa0[2];
    int n;                            /* 0xa8 */
    signed char state;                /* 0xac */
    int b0, b4, b8, bc, c0, c4;
    int *pc8;                         /* 0xc8 */
    int cc, d0;
    int d4, d8;
    CriGrpCb dc;                      /* 0xdc */
};

struct CriFader {
    signed char st;                   /* 0x00 */
    int i4, i8, ic, i10, i14;
    signed char curve;                /* 0x18 */
    int i1c, i20, i24, i28;
    void (*cb1)(CriFadeGrp *, int);   /* 0x2c */
    CriFadeGrp *a1;
    int b1;
    void (*cb2)(CriFadeGrp *, int);   /* 0x38 */
    CriFadeGrp *a2;
    int b2;
};

#endif
