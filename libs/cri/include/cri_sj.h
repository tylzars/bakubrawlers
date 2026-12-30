/* stream joint: the interface of the CRI byte streams, and the spans it hands out */
#ifndef CRI_SJ_H
#define CRI_SJ_H

typedef struct CriSpan {
    void *ptr;
    int len;
} CriSpan;

struct CriVObj;
typedef struct CriVt {
    int pad[3];
    void (*destroy)(struct CriVObj *);                             /* 0x0c */
    int pad10;
    void (*reset)(struct CriVObj *);                               /* 0x14 */
    void (*get)(struct CriVObj *, int, int, CriSpan *);            /* 0x18 */
    void (*put)(struct CriVObj *, int, CriSpan *);                 /* 0x1c */
    void (*commit)(struct CriVObj *, int, CriSpan *);              /* 0x20 */
    int (*size)(struct CriVObj *, int);                            /* 0x24 */
} CriVt;
typedef struct CriVObj {
    const CriVt *vt;
} CriVObj;

#endif
