#ifndef CRI_MPA_L2_H
#define CRI_MPA_L2_H

#include "cri_ahx_bitrd.h"
#include "cri_types.h"

typedef struct FrameHdr {
    int id, layer, nocrc, bitrate, freq, pad, priv, mode, modeext, copy, orig, emph;
} FrameHdr;

typedef struct QEnt {
    short grp, bits, cls, pad;
    int mul, add;
} QEnt;

typedef struct Bytes8 {
    u8 b[8];
} Bytes8;

/* the stream and subband information of a player */
typedef struct SbInfo {
    union {
        struct {
            int mHasHdrInfo;           /* 0x00 */
            int nch;               /* 0x04 */
        };
        u8 b[8];
    };
    int mSampleRate;               /* 0x08 */
    int mTotalSamples;             /* 0x0c */
    int sblimit;                   /* 0x10 */
    int bound;                     /* 0x14 */
    QEnt (*alloc)[16];             /* 0x18 */
    Pair16 p1c, p20, p24, p28, p2c, p30;
    union {
        Bytes8 mKeyBytes;               /* 0x34 */
        short mKeyMasks[4];
    };
} SbInfo;                          /* 0x3c */

void SndPlayerSetKey(void *player, void *key);
int CriMpaReadFrameHdr(CriBits *reader, FrameHdr *hdr);
void CriMpaSetSbInfo(FrameHdr *hdr, SbInfo *info);
void CriMpaReadAlloc(CriBits *reader, SbInfo *info, int (*alloc)[32]);
void CriMpaReadScaleFactors(CriBits *reader, SbInfo *info, int (*alloc)[32], int (*scaleSelect)[32],
                            int (*scaleFactors)[3][32]);
void CriMpaDecodeSamples(CriBits *reader, SbInfo *info, int (*alloc)[32], int (*scaleFactors)[3][32], long part,
                         short (*samples)[3][32], int *scaleTable);

#endif
