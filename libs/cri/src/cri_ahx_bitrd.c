/* CRI MPEG bit reader */
#include "cri_sj.h"
#include "cri_ahx_bitrd.h"
const int gCriBitsMasks[33] = {
    0x0,       0x1,       0x3,        0x7,        0xf,        0x1f,       0x3f,     0x7f,      0xff,
    0x1ff,     0x3ff,     0x7ff,      0xfff,      0x1fff,     0x3fff,     0x7fff,   0xffff,    0x1ffff,
    0x3ffff,   0x7ffff,   0xfffff,    0x1fffff,   0x3fffff,   0x7fffff,   0xffffff, 0x1ffffff, 0x3ffffff,
    0x7ffffff, 0xfffffff, 0x1fffffff, 0x3fffffff, 0x7fffffff, 0xffffffff,
};

extern void *memset(void *, int, int);
extern const int gCriBitsMasks[];
extern void CriBitsRefill(CriBits *);
extern void CriBitsSplitSpan(CriSpan *, int, CriSpan *, CriSpan *);

CriBits *CriBitsCreate(CriVObj *src, char *buf, int size)
{
    CriBits *reader;
    int dataSize, freeSize;
    if ((unsigned)size < 0x34) return 0;
    reader = (CriBits *) (((unsigned) buf + 7) & ~7);
    memset(reader, 0, 0x2c);
    reader->src = src;
    reader->pos = 0;
    dataSize = src->vt->size(src, 1);
    freeSize = src->vt->size(src, 0);
    reader->total = dataSize + freeSize;
    reader->chunk = reader->total / 4;
    reader->avail = 0;
    reader->base = 0;
    reader->len = 0;
    reader->cur = 0;
    reader->used = 1;
    return reader;
}

void CriBitsClear(CriBits *reader) {
    if (reader == 0) {
        return;
    }
    memset(reader, 0, 0x2c);
}

void CriBitsReset(CriBits *reader, CriVObj *src) {
    int dataSize, freeSize;
    if (reader == 0) {
        return;
    }
    memset(reader, 0, 0x2c);
    reader->src = src;
    reader->pos = 0;
    dataSize = src->vt->size(src, 1);
    freeSize = src->vt->size(src, 0);
    reader->total = dataSize + freeSize;
    reader->chunk = reader->total / 4;
    reader->avail = 0;
    reader->base = 0;
    reader->len = 0;
    reader->cur = 0;
    reader->used = 1;
}

void CriBitsRefill(CriBits *reader) {
    CriSpan span;
    CriSpan rest;
    int count = (0x20 - reader->bits) / 8;
    unsigned char *data;
    int acc;
    if (reader->avail < 4) {
        int len = reader->len;
        CriSpan *spanPtr = &span;
        span.ptr = reader->base;
        span.len = len;
        if (len != 0) {
            CriBitsSplitSpan(spanPtr, len - reader->avail, spanPtr, &rest);
            reader->src->vt->commit(reader->src, 0, &span);
            reader->src->vt->put(reader->src, 1, &rest);
        }
        reader->src->vt->get(reader->src, 1, reader->chunk, (CriSpan *) &reader->base);
        reader->cur = reader->base;
        reader->avail = reader->len;
    }
    if (count >= reader->avail) {
        count = reader->avail;
    }
    if (count == 3) {
        data = reader->cur;
        acc = reader->acc;
        acc = (acc << 8) | *data++;
        acc = (acc << 8) | *data++;
        acc = (acc << 8) | *data++;
        reader->cur = data;
        reader->acc = acc;
        reader->bits += 0x18;
        reader->avail -= 3;
    } else if (count == 2) {
        data = reader->cur;
        acc = reader->acc;
        acc = (acc << 8) | *data++;
        acc = (acc << 8) | *data++;
        reader->cur = data;
        reader->acc = acc;
        reader->bits += 0x10;
        reader->avail -= 2;
    } else if (count == 1) {
        data = reader->cur;
        acc = reader->acc;
        acc = (acc << 8) | *data++;
        reader->cur = data;
        reader->acc = acc;
        reader->bits += 8;
        reader->avail -= 1;
    } else if (count == 4) {
        data = reader->cur;
        acc = reader->acc;
        acc = (acc << 8) | *data++;
        acc = (acc << 8) | *data++;
        acc = (acc << 8) | *data++;
        acc = (acc << 8) | *data++;
        reader->cur = data;
        reader->acc = acc;
        reader->bits += 0x20;
        reader->avail -= 4;
    }
}

/* Same body as CriSplitSpan (cri_err.c) and CriPlaySplitSpan (cri_ahx_play.c), on CriSpan. */
void CriBitsSplitSpan(CriSpan *src, int limit, CriSpan *head, CriSpan *tail) {
    int len = src->len;
    char *p = src->ptr;
    head->ptr = p;
    head->len = len;
    tail->len = len;
    if (head->len > limit) {
        head->len = limit;
    }
    tail->len = tail->len - head->len;
    if (tail->len == 0) {
        tail->ptr = 0;
    } else {
        tail->ptr = (char *) head->ptr + head->len;
    }
}

/* Tops acc up first (CriBitsRefill), as CriBitsRead does; 1 when CriBitsRead(r, n) would take n bits. */
int CriBitsCanRead(CriBits *reader, int count) {
    if (reader->bits < count) {
        CriBitsRefill(reader);
    }
    if (count > reader->bits) {
        return 0;
    }
    return 1;
}

/* When fewer than n bits are left it drops them (pos still advances) and returns 0. */
int CriBitsRead(CriBits *reader, int count) {
    int shift, value, acc;
    if (reader->bits < count) {
        CriBitsRefill(reader);
    }
    if (count > reader->bits) {
        reader->pos += reader->bits;
        reader->bits = 0;
        return 0;
    }
    acc = reader->acc;
    shift = reader->bits - count;
    value = gCriBitsMasks[count];
    reader->bits = shift;
    value &= acc >> shift;
    reader->pos += count;
    return value;
}

int CriBitsGetPos(CriBits *reader) {
    return reader->pos;
}   /* in bits, taken or dropped */

int CriBitsIsEmpty(CriBits *reader) {
    if (reader->src->vt->size(reader->src, 1) == 0 && reader->bits == 0 && reader->avail == 0) {
        return 1;
    }
    return 0;
}

int CriBitsFindSync(CriBits *reader) {
    int misalign;
    int code;
    int mask;
    mask = gCriBitsMasks[12];
    misalign = CriBitsGetPos(reader) & 7;
    if (misalign) {
        CriBitsRead(reader, 8 - misalign);
    }
    code = CriBitsRead(reader, 12);
    if (CriBitsIsEmpty(reader) == 0) {
        do {
            if ((code & mask) == 0xfff) {
                return 1;
            }
            if (code == 0x8001000c) {
                return 2;
            }
            code = CriBitsRead(reader, 4) | (code << 4);
        } while (CriBitsIsEmpty(reader) == 0);
    }
    return -1;
}
