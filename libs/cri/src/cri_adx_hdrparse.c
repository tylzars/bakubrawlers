/* ADX header parse */
#include "cri_adx_hdrparse.h"

extern void CriHdrReadBasic(unsigned char *, CriHdr *);
extern void CriHdrReadNumLoops(unsigned char *, CriHdr *);
extern void CriHdrLoopRead(unsigned char *, CriHdrLoop *);
extern void CriHdrChannelRead(unsigned char *, CriHdrChannel *);

void CriHdrReadBasic(unsigned char *src, CriHdr *hdr) {
    ((signed char *) hdr)[0] = ((signed char *) src)[0];
    ((signed char *) hdr)[1] = ((signed char *) src)[1];
    ((signed char *) hdr)[2] = ((signed char *) src)[2];
    ((signed char *) hdr)[3] = ((signed char *) src)[3];
    hdr->mSampleRate = (src[4] << 24) | (src[5] << 16) | (src[6] << 8) | src[7];
    hdr->mTotalSamples = (src[8] << 24) | (src[9] << 16) | (src[10] << 8) | src[11];
    hdr->mCutoffHz = (src[12] << 8) | src[13];
    hdr->mVersion = ((signed char *) src)[14];
    hdr->mKeyType = ((signed char *) src)[15];
}

void CriHdrReadNumLoops(unsigned char *src, CriHdr *hdr) {
    hdr->mNumLoops = (src[2] << 8) | src[3];
}

void CriHdrLoopRead(unsigned char *src, CriHdrLoop *loop) {
    loop->w0 = (src[0] << 8) | src[1];
    loop->w2 = (src[2] << 8) | src[3];
    loop->mStartSample = (src[4] << 24) | (src[5] << 16) | (src[6] << 8) | src[7];
    loop->mStartByte = (src[8] << 24) | (src[9] << 16) | (src[10] << 8) | src[11];
    loop->mEndSample = (src[12] << 24) | (src[13] << 16) | (src[14] << 8) | src[15];
    loop->mEndByte = (src[16] << 24) | (src[17] << 16) | (src[18] << 8) | src[19];
}

void CriHdrChannelRead(unsigned char *src, CriHdrChannel *channel) {
    signed char *signedSrc = (signed char *) src;
    channel->w0 = (src[0] << 8) | src[1];
    if (channel->w0 > 0) {
        channel->w2 = (src[2] << 8) | src[3];
    }
    channel->b4 = signedSrc[4];
    if (channel->b4 > 0) {
        channel->b5 = signedSrc[5];
    }
    channel->b6 = signedSrc[6];
    if (channel->b6 > 0) {
        channel->b7 = signedSrc[7];
    }
    channel->b8 = signedSrc[8];
    if (channel->b8 > 0) {
        channel->b9 = signedSrc[9];
    }
    channel->ba = signedSrc[10];
    if (channel->ba > 0) {
        channel->bb = signedSrc[11];
    }
}

/* dst == 0: stores only the length (*outsize). The loop-entry reads all use the same src (src is not moved),
   so the channel records start right after the 4-byte count. */
int CriHdrParse(unsigned char *src, int size, int *outsize, CriHdr *dst)
{
    long length;
    long i;
    if (outsize) *outsize = 0;
    if (size < 4) return -1;
    if ((unsigned short)((src[0] << 8) | src[1]) != 0x8000) return -4;
    length = (src[2] << 8) | src[3];
    if (outsize) {
        *outsize = length;
    }
    if (dst == 0) return 0;
    if (size < length + 4) {
        return -2;
    }
    if (length - 6 < 0x10) {
        return -2;
    }
    CriHdrReadBasic(src + 4, dst);
    src += 0x14;
    length -= 0x16;
    if (dst->mVersion == 4) {
        src += 0xc;
        length -= 0xc;
    }
    if (length < 4) {
        return 0;
    }
    CriHdrReadNumLoops(src, dst);
    src += 4;
    if (length < dst->mNumLoops * 0x14) {
        return 0;
    }
    for (i = 0; i < dst->mNumLoops; i++) {
        CriHdrLoopRead(src, &dst->mLoops[i]);
    }
    length -= dst->mNumLoops * 0x14;
    for (i = 0; i < dst->mNumChannels; i++) {
        if (length < 0xc) {
            return 0;
        }
        CriHdrChannelRead(src, &dst->u.b[i]);
        src += 0xc;
        length -= 0xc;
    }
    return 0;
}

