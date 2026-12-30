/* CRI MPEG audio: synthesis windowing.
   The 16 functions are one routine specialised for the 16 ring-buffer start positions; a tap whose offset
   would run past the 1024-sample ring wraps to its start. */
#pragma dont_inline on
#define WIN_E(t) ((((t) >> 1) * 128) + (((t) & 1) * 96))
#define WIN_X(t, r) ((WIN_E(t) + 64 * (r)) >= 1024 ? WIN_E(t) - 1024 : WIN_E(t))
#define WIN_PAIR(k, r)                       \
    s += *w++ * p[WIN_X(2 * (k), r)];        \
    s += *w++ * p[WIN_X(2 * (k) + 1, r)];

#define WIN_FUNC(name, r)                                               \
    void name(short *v, short *w, short *out) {                         \
        int i;                                                          \
        for (i = 32; i > 0; i--) {                                      \
            short *p = v;                                               \
            int s = 0;                                                  \
            v++;                                                        \
            WIN_PAIR(0, r) WIN_PAIR(1, r) WIN_PAIR(2, r) WIN_PAIR(3, r) \
            WIN_PAIR(4, r) WIN_PAIR(5, r) WIN_PAIR(6, r) WIN_PAIR(7, r) \
            if (s > 0x3fff800) *out++ = 0x7fff;                         \
            else if (s < -0x4000000) *out++ = -0x8000;                  \
            else *out++ = s >> 11;                                      \
        }                                                               \
    }

WIN_FUNC(CriMpSynWindow0, 0)
WIN_FUNC(CriMpSynWindow1, 1)
WIN_FUNC(CriMpSynWindow2, 2)
WIN_FUNC(CriMpSynWindow3, 3)
WIN_FUNC(CriMpSynWindow4, 4)
WIN_FUNC(CriMpSynWindow5, 5)
WIN_FUNC(CriMpSynWindow6, 6)
WIN_FUNC(CriMpSynWindow7, 7)
WIN_FUNC(CriMpSynWindow8, 8)
WIN_FUNC(CriMpSynWindow9, 9)
WIN_FUNC(CriMpSynWindow10, 10)
WIN_FUNC(CriMpSynWindow11, 11)
WIN_FUNC(CriMpSynWindow12, 12)
WIN_FUNC(CriMpSynWindow13, 13)
WIN_FUNC(CriMpSynWindow14, 14)
WIN_FUNC(CriMpSynWindow15, 15)
